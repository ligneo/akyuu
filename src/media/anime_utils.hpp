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

#pragma once

#include <string>

namespace anime {

enum class Status;
struct Details;

Status airingStatus(const Details& item);
bool isAiredYet(const Details& item);
bool isFinishedAiring(const Details& item);

int estimateEpisodeCount(const Details& item, const int lastKnownEpisode);
int estimateEpisodeLength(const Details& item);
int estimateLastAiredEpisodeNumber(const Details& item);

// v1's estimate from the days since a TV series started airing, one episode a week. `episodeCount`
// is 0 when unknown. Past 13 weeks a still airing series is not guessed at, rather than taken as
// fully aired.
constexpr int lastAiredFromDays(const int days, const int episodeCount) {
  if (days < 0) return 0;
  const int weeks = days / 7;
  if (episodeCount > 0 && weeks >= episodeCount) return episodeCount;
  return weeks < 13 ? weeks + 1 : 0;
}

bool isNsfw(const Details& item);
bool isStale(const Details& item);

std::string preferredTitle(const Details& item);

}  // namespace anime
