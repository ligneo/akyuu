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
// season ("2nd Season Special") instead of the season itself.
std::string lookupTitle(const Episode& episode) {
  auto title = seriesTitle(episode);
  if (title.empty()) return title;

  const auto season = toInt(episode.element(anitomy::ElementKind::Season));
  const bool isSpecial = isSpecialSeason(episode);
  if (season <= 1 && !isSpecial) return title;

  const auto episodeTitle = episode.element(anitomy::ElementKind::EpisodeTitle);
  if (episodeTitle.starts_with("Part ") || episodeTitle.starts_with("Cour ")) {
    title = std::format("{} {}", title, episodeTitle);
  }

  // Only the types that are entries of their own. "TV" is often a tag in the file name of an
  // ordinary episode, and the season would no longer be found with it.
  static const std::vector<std::string> entryTypes{
      "Gekijouban", "Movie", "OAD", "OAV", "ONA", "OVA", "SP", "Special", "Specials",
  };
  const auto type = episode.element(anitomy::ElementKind::Type);
  const bool isEntryType = std::ranges::any_of(entryTypes, [&type](const std::string& entryType) {
    return compareStrings(type, entryType, Qt::CaseInsensitive) == 0;
  });
  if (isEntryType && !title.ends_with(type)) {
    title = std::format("{} {}", title, type);
  } else if (isSpecial && !isEntryType) {
    title = std::format("{} Special", title);
  }

  return title;
}

bool isSpecialSeason(const Episode& episode) {
  return std::ranges::contains(episode.elements(anitomy::ElementKind::Season), "00");
}

}  // namespace track::recognition
