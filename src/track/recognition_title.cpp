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

#include <algorithm>
#include <anitomy.hpp>
#include <format>
#include <optional>
#include <string>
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

  const auto& elements = episode.elements();
  const auto title =
      std::ranges::find(elements, anitomy::ElementKind::Title, &anitomy::Element::kind);

  for (const auto& element : elements) {
    if (element.kind != anitomy::ElementKind::Type) continue;

    const bool isEntryType = std::ranges::any_of(entryTypes, [&element](const std::string& type) {
      return compareStrings(element.value, type, Qt::CaseInsensitive) == 0;
    });
    if (!isEntryType) continue;

    // Anitomy leaves the word in the title, where it can be a part of the name (e.g. `Special A`)
    const bool isInTitle = title != elements.end() && element.position >= title->position &&
                           element.position < title->position + title->value.size();
    if (isInTitle && !title->value.ends_with(element.value)) continue;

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

}  // namespace

std::string seriesTitle(const Episode& episode) {
  auto title = episode.element(anitomy::ElementKind::Title);
  if (title.empty()) return title;

  const auto season = toInt(episode.element(anitomy::ElementKind::Season));
  if (season > 1) title = std::format("{} Season {}", title, season);

  // A later part is an entry of its own too, and its episodes are counted from 1 again
  if (const auto part = partNumber(episode); part > 1) {
    title = std::format("{} Part {}", title, part);
  }

  return title;
}

// Sequels are separate entries with titles of their own (e.g. "Sousou no Frieren 2nd Season"),
// while file names only have the season number. Appending the season to the title is enough to
// tell them apart, because normalization reduces both forms to the same number. Like v1, the part
// and the type are appended as well, so that "Season 2 Special" finds the special of the second
// season ("2nd Season Special") instead of the season itself. The specials of the first season are
// entries of their own too, so unlike v1 the type is appended without a season number as well.
std::string lookupTitle(const Episode& episode) {
  auto title = seriesTitle(episode);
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

std::vector<TitleCandidate> titleCandidates(const Episode& episode) {
  // Falling back to the bare title would match the first season instead, which is worse than not
  // recognizing the episode at all, because the list would be updated for the wrong entry.
  std::vector<TitleCandidate> candidates{{.title = lookupTitle(episode)}};

  // Films and OVAs are released among the specials with their own title as well (e.g.
  // `Film Title S00E01`), and AniList gives some specials the very title of their series. A series
  // of that title is only the one that the special belongs to.
  const auto type = entryType(episode);
  if (type.empty() && !isSpecialSeason(episode)) return candidates;

  const auto title = seriesTitle(episode);
  const auto bareTitle = withoutType(title, type);

  // Services do not agree on what is an OVA and what is a special, or on which ONA is a series. The
  // type has to be the same only when the entry is found by leaving a word out of the title.
  std::vector<anime::Type> types{anime::Type::Movie, anime::Type::Ova, anime::Type::Special};
  if (compareStrings(type, "ONA", Qt::CaseInsensitive) == 0) {
    types = {};
  } else if (bareTitle != title) {
    types = {toAnimeType(type)};
  }

  candidates.push_back({.title = bareTitle, .types = types});

  return candidates;
}

bool isSpecialSeason(const Episode& episode) {
  return std::ranges::contains(episode.elements(anitomy::ElementKind::Season), "00");
}

}  // namespace track::recognition
