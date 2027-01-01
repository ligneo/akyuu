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

#include "recognition.hpp"

#include <QDate>
#include <QFileInfo>
#include <QRegularExpression>
#include <algorithm>
#include <anitomy.hpp>
#include <format>
#include <optional>
#include <ranges>
#include <tuple>
#include <vector>

#include "akyuu/settings.hpp"
#include "base/string.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list_utils.hpp"
#include "media/anime_utils.hpp"
#include "track/episode.hpp"
#include "track/recognition_cache.hpp"
#include "track/recognition_normalize.hpp"
#include "track/recognition_path.hpp"
#include "track/recognition_relations.hpp"
#include "track/recognition_validate.hpp"

namespace track::recognition {

namespace {

QString formatEpisodeRange(const std::pair<int, int>& range) {
  if (range.second > range.first) return u"%1-%2"_s.arg(range.first).arg(range.second);
  return QString::number(range.first);
}

// An entry that has not started yet cannot be what is played or downloaded. Often only the month or
// the year of the start is known, and some first episodes can be watched a few days early.
bool isUpcoming(const anime::Details& item) {
  const auto& date = item.date_started;
  if (!date.year() || anime::isAiredYet(item)) return false;

  const QDate earliest{date.year(), std::max<int>(date.month(), 1), std::max<int>(date.day(), 1)};
  return earliest > QDate::currentDate().addDays(7);
}

// A series can carry any year it ran in, and services can be a year apart on when an anime started.
// The latter only counts when the title is the very same, as sequels often follow a year later.
bool isPossibleYear(const anime::Details& item, const int year, const bool sameTitle) {
  const int started = item.date_started.year();
  if (!year || !started) return true;
  if (sameTitle && std::abs(year - started) == 1) return true;

  const int finished = item.date_finished.year();
  const bool isAiring = !finished && item.status == anime::Status::Airing;

  return year >= started && (isAiring || year <= std::max(started, finished));
}

struct Candidate {
  const anime::Details* item;
  bool aired;
  bool userTitle;  // given by the user
  bool sameYear;
  int distance;  // between the punctuation of the titles
  bool inList;
  float weight;

  // Higher comes first
  auto rank() const {
    return std::tuple{aired, userTitle, sameYear, -distance, inList, weight};
  }
};

std::vector<Candidate> findCandidates(const TitleCandidate& title) {
  std::vector<Candidate> candidates;

  const auto data = cache()->find(normalize(title.title));
  if (!data) return candidates;

  const auto punctuation = titlePunctuation(title.title);

  for (const auto& match : data->matches) {
    const auto item = anime::db.item(match.id);
    if (!item) continue;
    if (!title.types.empty() && !std::ranges::contains(title.types, item->type)) continue;

    const int distance = punctuationDistance(punctuation, match.punctuation);
    if (!isPossibleYear(*item, title.year, distance == 0)) continue;

    const bool sameYear = title.year > 0 && item->date_started.year() == title.year;
    if (isUpcoming(*item)) {
      if (sameYear) return {};  // the name is not that of an older one either
      continue;
    }

    const Candidate candidate{
        .item = item,
        .aired = item->status == anime::Status::Unknown || anime::isAiredYet(*item),
        .userTitle = match.weight > 1.0f,
        .sameYear = sameYear,
        .distance = distance,
        .inList = anime::list::isInList(anime::db.entry(match.id)),
        .weight = match.weight,
    };

    const auto it = std::ranges::find(candidates, item, &Candidate::item);
    if (it == candidates.end()) {
      candidates.push_back(candidate);
    } else if (candidate.rank() > it->rank()) {
      *it = candidate;
    }
  }

  std::ranges::stable_sort(candidates, std::ranges::greater{}, &Candidate::rank);

  return candidates;
}

struct Identity {
  const anime::Details* item;
  std::optional<std::pair<int, int>> episodeRange{};  // when the episode is one of another entry
};

std::optional<Identity> resolve(const Episode& episode, const anime::Details& item) {
  const auto range = episode.episodeNumberRange();
  const auto redirect = range ? findRedirection(item.id, *range) : std::nullopt;

  // Without an episode count any number goes, so what is known about its sequel comes first
  const bool isSequel = redirect && item.episode_count < 1;
  if (!isSequel && isValidEpisodeNumber(episode, item)) return Identity{.item = &item};

  if (!range) {
    // Some films are listed with an episode for each of their parts, and released as a single file
    if (item.type != anime::Type::Movie || episode.contains(anitomy::ElementKind::Part)) {
      return std::nullopt;
    }
    return Identity{.item = &item, .episodeRange = std::pair{1, item.episode_count}};
  }

  if (!redirect) return std::nullopt;

  // The episode keeps its number when nothing is known about the entry it belongs to
  const auto target = anime::db.item(redirect->id);
  if (!target) return std::nullopt;

  qDebug() << u"Redirection: %1:%2 -> %3:%4"_s.arg(item.id)
                  .arg(formatEpisodeRange(*range))
                  .arg(redirect->id)
                  .arg(formatEpisodeRange(redirect->episode_range));

  return Identity{.item = target, .episodeRange = redirect->episode_range};
}

// Picks between entries that the title fits equally well. Like v1, none is taken when nothing tells
// them apart, because the list would be updated for the wrong one.
const Identity* pick(const Episode& episode, const std::vector<Identity>& identities) {
  std::vector<const Identity*> left;
  for (const auto& identity : identities) left.push_back(&identity);

  const auto narrow = [&left](const auto& predicate) {
    const auto isOther = [&](const Identity* identity) { return !predicate(*identity->item); };
    if (!std::ranges::all_of(left, isOther)) std::erase_if(left, isOther);
  };

  // AniList gives some specials the very title of their series, and file names tell which it is
  const auto types = episode.elements(anitomy::ElementKind::Type);
  const bool isSeries = std::ranges::all_of(types, [](const std::string& type) {
    return compareStrings(type, "TV", Qt::CaseInsensitive) == 0;
  });
  if (isSeries && episode.contains(anitomy::ElementKind::Episode)) {
    narrow([](const anime::Details& item) { return item.episode_count != 1; });
    narrow([](const anime::Details& item) {
      return item.type == anime::Type::Tv || item.type == anime::Type::Ona;
    });
  }

  if (left.size() == 1) return left.front();

  qDebug() << "More than one anime has the title:"
           << QString::fromStdString(episode.element(anitomy::ElementKind::Title));

  return nullptr;
}

int identifyByTitle(Episode& episode, const TitleCandidate& title) {
  const auto candidates = findCandidates(title);
  if (candidates.empty()) return anime::kUnknownId;

  if (title.hasNumber) episode.removeElements(anitomy::ElementKind::Episode);

  bool isExact = false;

  for (auto it = candidates.begin(); it != candidates.end();) {
    const auto end = std::find_if_not(
        it, candidates.end(), [&it](const Candidate& other) { return other.rank() == it->rank(); });

    // The title is written just like this one, so the episode is not from a lookalike either
    if (isExact && it->distance > 0) break;

    std::vector<Identity> identities;
    for (const auto& candidate : std::ranges::subrange(it, end)) {
      if (const auto identity = resolve(episode, *candidate.item)) identities.push_back(*identity);
    }

    if (!identities.empty()) {
      const auto* identity = pick(episode, identities);
      if (!identity) return anime::kUnknownId;
      if (identity->episodeRange) episode.setEpisodeNumberRange(*identity->episodeRange);
      return identity->item->id;
    }

    isExact = it->distance == 0 && it->weight == 1.0f;
    it = end;
  }

  return anime::kUnknownId;
}

// A fractional episode number (e.g. `7.5`) almost always belongs to a recap or special that is
// listed as a separate entry. Taking it as episode 7 would update the wrong entry, so the number is
// moved into the title instead, as v1 did.
void moveFractionalNumberToTitle(Episode& episode) {
  const auto number = episode.element(anitomy::ElementKind::Episode);

  if (!number.contains('.')) return;

  const auto title =
      std::ranges::find(episode.elements(), anitomy::ElementKind::Title, &anitomy::Element::kind);
  const auto position = title != episode.elements().end() ? title->position : 0;
  const auto text = title != episode.elements().end() ? title->value : std::string{};
  episode.removeElements(anitomy::ElementKind::Title);
  episode.addElement(anitomy::ElementKind::Title, std::format("{} Episode {}", text, number),
                     position);
  episode.removeElements(anitomy::ElementKind::Episode);
}

// Another way to read a name whose start was taken for something else than the title
std::optional<std::string> otherReading(const std::string& source) {
  const auto text = QString::fromStdString(source);

  // The title is in brackets, where the group usually is (e.g. `[Oshi no Ko] - 01`)
  static const QRegularExpression brackets{u"^\\[([^\\]]+)\\]\\s*((?:-|\\(\\d{4}\\)|S\\d).+)$"_s};
  if (const auto match = brackets.match(text); match.hasMatch()) {
    return u"%1 %2"_s.arg(match.captured(1), match.captured(2)).toStdString();
  }

  // The title starts with what looks like the number of a recap (e.g. `2.5 Jigen no Ririsa - 01`).
  // The dot makes no difference when the title is looked up.
  static const QRegularExpression number{u"^(?:\\[[^\\]]+\\]\\s*)?(\\d+)\\.(\\d+\\s+\\D.+)$"_s};
  if (const auto match = number.match(text); match.hasMatch()) {
    return (match.captured(1) + match.captured(2)).toStdString();
  }

  return std::nullopt;
}

int identifyReading(Episode& episode) {
  moveFractionalNumberToTitle(episode);

  if (!isValidEpisodeType(episode)) return anime::kUnknownId;

  for (const auto& title : titleCandidates(episode)) {
    auto identified = episode;
    const auto id = identifyByTitle(identified, title);
    if (id == anime::kUnknownId) continue;
    episode = std::move(identified);
    return id;
  }

  return anime::kUnknownId;
}

}  // namespace

Episode parse(std::string_view input, const anitomy::Options options) {
  Episode episode;

  // Strings the user wants ignored are removed first, because Anitomy has no option for them.
  std::string cleaned{input};
  for (const auto& ignored : akyuu::settings.recognitionIgnoredStrings()) {
    if (ignored.empty()) continue;
    for (auto pos = cleaned.find(ignored); pos != std::string::npos;
         pos = cleaned.find(ignored, pos)) {
      cleaned.erase(pos, ignored.length());
    }
  }

  auto elements = anitomy::parse(cleaned, options);
  episode.setElements(elements);
  episode.setSource(cleaned);

  return episode;
}

Episode parseFileInfo(const QFileInfo& info, const anitomy::Options options) {
  const auto fileName = info.fileName().toStdString();

  Episode episode = track::recognition::parse(fileName, options);

  if (!episode.contains(anitomy::ElementKind::Title) &&
      akyuu::settings.recognitionLookupParentDirectories()) {
    const auto parsed = parseParentDirectories(info);
    if (!parsed.title.empty()) {
      episode.addElement(anitomy::ElementKind::Title, parsed.title);
      episode.setSource({});  // the title is not in the file name
    }
    if (!parsed.season.empty() && !episode.contains(anitomy::ElementKind::Season)) {
      episode.addElement(anitomy::ElementKind::Season, parsed.season);
    }
  }

  return episode;
}

int identify(Episode& episode) {
  cache()->init();

  if (const auto id = identifyReading(episode); id != anime::kUnknownId) return id;

  const auto reading = otherReading(episode.source());
  if (!reading) return anime::kUnknownId;

  auto other = parse(*reading);
  const auto id = identifyReading(other);
  if (id != anime::kUnknownId) episode = std::move(other);

  return id;
}

bool isVideoFile(const Episode& episode) {
  // This relies on Anitomy tagging `FileExtension` only for video
  // container extensions.
  return episode.contains(anitomy::ElementKind::FileExtension);
}

}  // namespace track::recognition
