/**
 * Akyuu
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

#include "media/anime_list_utils.hpp"
#include "media/anime_utils.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {

void require(float actual, float expected, const char* message) {
  if (std::fabs(actual - expected) < 0.001f) return;
  std::cerr << message << ": got " << actual << ", expected " << expected << '\n';
  std::exit(EXIT_FAILURE);
}

void require(int actual, int expected, const char* message) {
  if (actual == expected) return;
  std::cerr << message << ": got " << actual << ", expected " << expected << '\n';
  std::exit(EXIT_FAILURE);
}

}  // namespace

int main() {
  using anime::list::progressRatio;

  require(progressRatio(6, 12, 6), 0.5f, "a known count should give the watched share");
  require(progressRatio(15, 12, 15), 1.0f, "watching past the count should fill the bar");
  require(progressRatio(0, 12, 4), 0.0f, "nothing watched should leave the bar empty");

  // Estimated counts (12, 26, 52) come from `estimateEpisodeCount`
  require(progressRatio(3, 12, 3), 0.25f, "an estimated count should be used like a known one");
  require(progressRatio(0, 26, 14), 0.0f, "nothing watched should leave an estimated bar empty");

  // A long series with no estimate
  require(progressRatio(0, 0, 0), 0.0f, "nothing watched should leave the bar empty");
  require(progressRatio(60, 0, 60), 0.8f, "an up to date long series should stop at 80%");
  require(progressRatio(30, 0, 60), 0.4f, "a long series halfway through should be at 40%");
  require(progressRatio(70, 0, 60), 0.8f, "watching past the last aired should stop at 80%");

  // The last aired episode, estimated one a week from the start, as v1 does
  using anime::lastAiredFromDays;
  require(lastAiredFromDays(-1, 0), 0, "a series that has not started should have nothing aired");
  require(lastAiredFromDays(-6, 12), 0, "nothing should air in the week before the start");
  require(lastAiredFromDays(0, 0), 1, "the first day should have the first episode");
  require(lastAiredFromDays(7, 0), 2, "a week later the second episode should be out");
  require(lastAiredFromDays(84, 0), 13, "the 13th week should still be estimated");
  require(lastAiredFromDays(91, 0), 0, "a longer series should not be guessed at");
  require(lastAiredFromDays(84, 12), 12, "a known count should be the most there is");
  require(lastAiredFromDays(200, 12), 12, "a finished count should stay at the count");
  // Meitantei Precure! on 15 December 2026: 51 episodes, week 45, 45 aired on AniList. Taking it
  // as fully aired drew every episode as aired.
  require(lastAiredFromDays(45 * 7, 51), 0, "an airing series past 13 weeks is not all aired");

  // One last episode number for every part of the bar
  using anime::list::lastEpisodeNumber;
  require(lastEpisodeNumber(5, 0, 45, 0), 45, "the service should count when nothing is guessed");
  require(lastEpisodeNumber(5, 0, 8, 11), 11, "the estimate should count when it is ahead");
  require(lastEpisodeNumber(5, 14, 0, 0), 14, "episodes on disk should count without a service");
  require(lastEpisodeNumber(20, 0, 19, 0), 20, "watched episodes should count when ahead");

  return EXIT_SUCCESS;
}
