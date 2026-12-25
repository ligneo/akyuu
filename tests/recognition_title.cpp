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

#include <cstdlib>
#include <iostream>
#include <string>

#include "track/episode.hpp"
#include "track/recognition.hpp"

namespace {

using track::Episode;
using track::recognition::lookupTitle;

Episode parse(const std::string& name) {
  Episode episode;
  auto elements = anitomy::parse(name);
  episode.setElements(elements);
  return episode;
}

void require(const std::string& title, const std::string& expected, const char* message) {
  if (title == expected) return;
  std::cerr << message << ": \"" << title << "\" instead of \"" << expected << "\"\n";
  std::exit(EXIT_FAILURE);
}

}  // namespace

int main() {
  require(lookupTitle(parse("[Group] Title - 05 [1080p].mkv")), "Title",
          "an ordinary episode should be looked up by its title");
  require(lookupTitle(parse("[Group] Title S2 - 05 [1080p].mkv")), "Title Season 2",
          "a later season should be appended");

  // A later part is a separate entry, and the first one would be updated instead.
  require(lookupTitle(parse("[Group] Title Part 2 - 05 [1080p].mkv")), "Title Part 2",
          "a later part should be appended");
  require(lookupTitle(parse("[Group] Title Cour 2 - 05 [1080p].mkv")), "Title Part 2",
          "a cour should be looked up as a part");
  require(lookupTitle(parse("[Group] Title 2nd Cour - 05 [1080p].mkv")), "Title Part 2",
          "a cour can come after its number");
  require(lookupTitle(parse("[Group] Title S3 P2 - 05 [1080p].mkv")), "Title Season 3 Part 2",
          "a part can be abbreviated after the season");
  require(lookupTitle(parse("[Group] Title 3rd Season Part 2 - 05 [1080p].mkv")),
          "Title Season 3 Part 2", "a part of a later season should be appended after the season");
  require(lookupTitle(parse("[Group] Title Part 1 - 05 [1080p].mkv")), "Title",
          "the first part should be looked up by the title");
  require(lookupTitle(parse("[Group] Title (Part 2) [1080p]")), "Title Part 2",
          "a batch of a later part should be looked up with the part");

  // A part after the episode says nothing about the entry.
  require(lookupTitle(parse("[Group] Title - 05 - The Battle Part 2 [1080p].mkv")), "Title",
          "a part in the episode title should be left out");
  require(lookupTitle(parse("[Group] Title - S01E17 (WEB 1080p) | Other Title Part 2")), "Title",
          "a part in another name of the series should be left out");

  // Season 0 holds the specials, which are not episodes of the series.
  require(lookupTitle(parse("[Group] Title - S00E02 [1080p].mkv")), "Title Special",
          "a special should not be looked up as the series");
  require(lookupTitle(parse("[Group] Title - S00E02 (OVA) [1080p].mkv")), "Title OVA",
          "a special with a type should be looked up with the type");
  require(track::recognition::seriesTitle(parse("[Group] Film Part 2 S00E01 [1080p].mkv")),
          "Film Part 2", "a film of a later part should keep its part");
  require(lookupTitle(parse("[Group] Title - S01E02 [1080p].mkv")), "Title",
          "the first season should be looked up by the title");

  // A redirection replaces the episode, which should not move it before the part.
  auto redirected = parse("[Group] Title Part 2 - 14 [1080p].mkv");
  redirected.setEpisodeNumberRange({2, 2});
  require(lookupTitle(redirected), "Title Part 2", "a redirected episode should keep its part");

  return EXIT_SUCCESS;
}
