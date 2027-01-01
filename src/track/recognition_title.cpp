/**
 * Akyuu
 * Copyright (C) 2010-2026, Eren Okka
 * Copyright (C) 2026, cenky <cenkkgl@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include <QRegularExpression>
#include <algorithm>
#include <anitomy.hpp>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/string.hpp"
#include "media/anime.hpp"
#include "track/episode.hpp"
#include "track/recognition.hpp"

namespace track::recognition {

namespace {

// The part of the series (e.g. `Title Part 2 - 05`, `Title 2nd Cour - 05`). One after the episode
// is in the episode title or in another name of the series, where the episodes can be counted
// differently (e.g. `Title S01E17 | Other Title Part 2`).
int partNumber(const Episode& episode) {
  const auto position = [&episode](const anitomy::ElementKind kind) {
    const auto it = std::ranges::find(episode.elements(), kind, &anitomy::Element::kind);
    return it != episode.elements().end() ? std::optional{it->position} : std::nullopt;
  };

  const auto part = position(anitomy::ElementKind::Part);
  const auto number = position(anitomy::ElementKind::Episode);
  if (!part || (number && *part > *number)) return 0;

  return toInt(episode.element(anitomy::ElementKind::Part));
}

// The type of an episode that is listed apart from its series (e.g. `Title Special`). "TV" is often
// a tag in the file name of an ordinary episode, and it would no longer be found with it.
std::string entryType(const Episode& episode) {
  static const std::vector<std::string> entryTypes{
      "Gekijouban", "Movie", "OAD", "OAV", "ONA", "OVA", "SP", "Special", "Specials",
  };

  const auto title = episode.element(anitomy::ElementKind::Title);

  for (const auto& element : episode.elements()) {
    if (element.kind != anitomy::ElementKind::Type) continue;

    const bool isEntryType = std::ranges::any_of(entryTypes, [&element](const std::string& type) {
      return compareStrings(element.value, type, Qt::CaseInsensitive) == 0;
    });
    if (!isEntryType) continue;

    // Anitomy leaves the word in the title, where it can be a part of the name (e.g. `Special A`)
    if (isInTitle(episode, element) && !title.ends_with(element.value)) continue;

    return element.value;
  }

  return {};
}

anime::Type toAnimeType(const std::string& type) {
  const auto is = [&type](const char* value) {
    return compareStrings(type, value, Qt::CaseInsensitive) == 0;
  };

  if (is("Movie") || is("Gekijouban")) return anime::Type::Movie;
  if (is("OVA") || is("OAV") || is("OAD")) return anime::Type::Ova;
  return anime::Type::Special;
}

std::string withoutType(std::string title, const std::string& type) {
  if (type.empty() || !title.ends_with(type)) return title;

  title.erase(title.size() - type.size());
  title.erase(title.find_last_not_of(" -_.") + 1);

  return title;
}

std::string withSeasonAndPart(const Episode& episode, std::string title) {
  if (title.empty()) return title;

  const auto season = toInt(episode.element(anitomy::ElementKind::Season));
  if (season > 1) title = std::format("{} Season {}", title, season);

  // A later part is an entry of its own too, and its episodes are counted from 1 again
  if (const auto part = partNumber(episode); part > 1) {
    title = std::format("{} Part {}", title, part);
  }

  return title;
}

std::string withType(const Episode& episode, std::string title) {
  if (title.empty()) return title;

  const auto season = toInt(episode.element(anitomy::ElementKind::Season));
  const bool isSpecial = isSpecialSeason(episode);

  if (season > 1 || isSpecial) {
    const auto episodeTitle = episode.element(anitomy::ElementKind::EpisodeTitle);
    if (episodeTitle.starts_with("Part ") || episodeTitle.starts_with("Cour ")) {
      title = std::format("{} {}", title, episodeTitle);
    }
  }

  const auto type = entryType(episode);
  if (!type.empty() && !title.ends_with(type)) {
    title = std::format("{} {}", title, type);
  } else if (isSpecial && type.empty()) {
    title = std::format("{} Special", title);
  }

  return title;
}

// The year that the entry itself aired in. In the name of a later season or a special it can be the
// year of the series instead (e.g. `Fruits Basket (2019) - S02E01`).
int entryYear(const Episode& episode) {
  const bool isSequel = seriesTitle(episode) != episode.element(anitomy::ElementKind::Title);
  if (isSequel || isSpecialSeason(episode)) return 0;
  return toInt(episode.element(anitomy::ElementKind::Year));
}

// The text from the title up to the technical details, or up to the episode number. Words that look
// like a part, a season or an episode title can belong to the title as well.
std::string wholeTitle(const Episode& episode, const bool withNumber) {
  const auto& elements = episode.elements();
  const auto title =
      std::ranges::find(elements, anitomy::ElementKind::Title, &anitomy::Element::kind);
  if (title == elements.end() || episode.source().empty()) return {};

  auto end = episode.source().size();
  for (const auto& element : elements) {
    if (element.position <= title->position) continue;
    // Words in the title can look like technical details too (e.g. `Final`)
    if (isInTitle(episode, element)) continue;
    switch (element.kind) {
      case anitomy::ElementKind::Title:
      case anitomy::ElementKind::EpisodeAlt:
      case anitomy::ElementKind::EpisodeTitle:
      case anitomy::ElementKind::Part:
      case anitomy::ElementKind::Season:
      case anitomy::ElementKind::Type:
      case anitomy::ElementKind::Volume:
        continue;
      case anitomy::ElementKind::Episode:
        if (withNumber) continue;
        break;
      case anitomy::ElementKind::FileChecksum:
        // A word can look like one as well (e.g. `DEDEDEDE`)
        if (!std::string_view{"[("}.contains(episode.source()[element.position - 1])) continue;
        break;
      default:
        break;
    }
    end = std::min(end, element.position);
  }
  if (end <= title->position) return {};

  auto text =
      QString::fromStdString(episode.source().substr(title->position, end - title->position));

  // A season that is not written in the title is left out of it, but never forgotten, or the first
  // season would be found instead (e.g. `Title (2011) - S02E05`).
  static const QRegularExpression seasonOfEpisode{u"\\bS(\\d+)[\\s._-]*E$"_s,
                                                  QRegularExpression::CaseInsensitiveOption};
  const auto match = seasonOfEpisode.match(text);
  if (match.hasMatch()) text.truncate(match.capturedStart());

  // Only what separates the title from the next part is removed, as a title can end with a dot
  static const QRegularExpression separator{u"(?:[\\s_]+-)?[\\s_]*[\\[(]?$"_s};
  text.remove(separator);

  int season = match.capturedView(1).toInt();
  for (const auto& element : elements) {
    if (element.kind == anitomy::ElementKind::Season && element.position >= end) {
      season = toInt(element.value);
    }
  }
  if (season > 1) return std::format("{} Season {}", text.toStdString(), season);

  return text.toStdString();
}

// Names of whole seasons end with a number that belongs to the title more often than they are of a
// single episode (e.g. `[Group] Gin no Saji 2 [BD 1080p]`), and only one of those has a dash or a
// word before its number.
bool isNumberInTitle(const Episode& episode) {
  if (episode.contains(anitomy::ElementKind::FileExtension)) return false;

  const auto& elements = episode.elements();
  const auto title =
      std::ranges::find(elements, anitomy::ElementKind::Title, &anitomy::Element::kind);
  const auto number =
      std::ranges::find(elements, anitomy::ElementKind::Episode, &anitomy::Element::kind);
  if (title == elements.end() || number == elements.end()) return false;

  return number->position == title->position + title->value.size() + 1;
}

}  // namespace

bool isInTitle(const Episode& episode, const anitomy::Element& element) {
  const auto& elements = episode.elements();
  const auto title =
      std::ranges::find(elements, anitomy::ElementKind::Title, &anitomy::Element::kind);
  if (title == elements.end() || element.position < title->position) return false;

  const auto offset = element.position - title->position;
  return offset < title->value.size() &&
         title->value.compare(offset, element.value.size(), element.value) == 0;
}

std::string seriesTitle(const Episode& episode) {
  return withSeasonAndPart(episode, episode.element(anitomy::ElementKind::Title));
}

// Sequels are separate entries with titles of their own (e.g. "Sousou no Frieren 2nd Season"),
// while file names only have the season number. Appending the season to the title is enough to
// tell them apart, because normalization reduces both forms to the same number. Like v1, the part
// and the type are appended as well, so that "Season 2 Special" finds the special of the second
// season ("2nd Season Special") instead of the season itself. The specials of the first season are
// entries of their own too, so unlike v1 the type is appended without a season number as well.
std::string lookupTitle(const Episode& episode) {
  return withType(episode, seriesTitle(episode));
}

namespace {

std::vector<TitleCandidate> partialTitleCandidates(const Episode& episode) {
  // Falling back to the bare title would match the first season instead, which is worse than not
  // recognizing the episode at all, because the list would be updated for the wrong entry.
  std::vector<TitleCandidate> candidates;

  // Anime that share their title are told apart by the year, which some have in the title as well
  // (e.g. `Hunter x Hunter (2011)`).
  const auto title = episode.element(anitomy::ElementKind::Title);
  const int year = toInt(episode.element(anitomy::ElementKind::Year));
  if (year > 0 && !title.empty()) {
    const auto titleWithYear = std::format("{} ({})", title, year);
    candidates.push_back({.title = withType(episode, withSeasonAndPart(episode, titleWithYear))});
  }

  // A few first seasons have the number in their title (e.g. `Fruits Basket 1st Season`)
  if (toInt(episode.element(anitomy::ElementKind::Season)) == 1 && !title.empty() &&
      seriesTitle(episode) == title) {
    candidates.push_back({
        .title = std::format("{} Season 1", title),
        .types = {anime::Type::Tv, anime::Type::Ona},
        .year = entryYear(episode),
    });
  }

  candidates.push_back({.title = lookupTitle(episode), .year = entryYear(episode)});

  // Films and OVAs are released among the specials with their own title as well (e.g.
  // `Film Title S00E01`), and AniList gives some specials the very title of their series. A series
  // of that title is only the one that the special belongs to.
  const auto type = entryType(episode);
  if (type.empty() && !isSpecialSeason(episode)) return candidates;

  const auto fullTitle = seriesTitle(episode);
  const auto bareTitle = withoutType(fullTitle, type);

  // Services do not agree on what is an OVA and what is a special, or on which ONA is a series. The
  // type has to be the same only when the entry is found by leaving a word out of the title.
  std::vector<anime::Type> types{anime::Type::Movie, anime::Type::Ova, anime::Type::Special};
  if (compareStrings(type, "ONA", Qt::CaseInsensitive) == 0) {
    types = {};
  } else if (bareTitle != fullTitle) {
    types = {toAnimeType(type)};
  }

  candidates.push_back({.title = bareTitle, .types = types});

  return candidates;
}

}  // namespace

std::vector<TitleCandidate> titleCandidates(const Episode& episode) {
  auto candidates = partialTitleCandidates(episode);

  if (isNumberInTitle(episode)) {
    const TitleCandidate numbered{
        .title = wholeTitle(episode, true),
        .year = entryYear(episode),
        .hasNumber = true,
    };
    // Single episodes are not released with a year
    const auto number = episode.element(anitomy::ElementKind::Episode);
    if (numbered.year > 0 && !number.starts_with('0')) return {numbered};

    candidates.insert(candidates.begin(), numbered);
  }

  // v1 put the parts of a name together again too, because some titles are taken for more than a
  // title (e.g. `NieR:Automata Ver1.1a Cour 2`, `Kizumonogatari Part 1: Tekketsu`).
  const auto title = wholeTitle(episode, false);
  if (!title.empty()) candidates.push_back({.title = title, .year = entryYear(episode)});

  const auto titleWithNumber = wholeTitle(episode, true);
  if (titleWithNumber != title) {
    candidates.push_back({.title = titleWithNumber, .year = entryYear(episode), .hasNumber = true});
  }

  return candidates;
}

bool isSpecialSeason(const Episode& episode) {
  return std::ranges::contains(episode.elements(anitomy::ElementKind::Season), "00");
}

}  // namespace track::recognition
