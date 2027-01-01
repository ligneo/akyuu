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
#include "track/recognition_normalize.hpp"
#include "track/recognition_validate.hpp"

namespace {

using track::Episode;
using track::recognition::isValidEpisodeType;
using track::recognition::lookupTitle;
using track::recognition::punctuationDistance;
using track::recognition::titlePunctuation;

Episode parse(const std::string& name) {
  Episode episode;
  auto elements = anitomy::parse(name);
  episode.setElements(elements);
  return episode;
}

// Every title that is looked up, in order, with the year that the entry needs to have
std::string allCandidates(const std::string& name) {
  auto episode = parse(name);
  episode.setSource(name);

  std::string text;
  for (const auto& candidate : track::recognition::titleCandidates(episode)) {
    if (!text.empty()) text += " | ";
    text += candidate.title;
    if (candidate.year) text += " <" + std::to_string(candidate.year) + ">";
    if (candidate.hasNumber) text += " #";
  }
  return text;
}

// The last title that is looked up, with the types that the entry can have
std::string lastCandidate(const std::string& name) {
  const auto candidate = track::recognition::titleCandidates(parse(name)).back();
  auto text = candidate.title;
  for (const auto type : candidate.types) {
    if (type == anime::Type::Movie) text += " +movie";
    if (type == anime::Type::Ova) text += " +ova";
    if (type == anime::Type::Special) text += " +special";
  }
  return text;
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

  // Specials of the first season are entries of their own as well.
  require(lookupTitle(parse("[Group] Title Special [1080p].mkv")), "Title Special",
          "a special should be looked up with its type");
  require(lookupTitle(parse("[Group] Title - 05 [TV][1080p].mkv")), "Title",
          "an episode tagged as TV should be looked up by the title");
  require(lookupTitle(parse("Isekai de Cheat Skill wo Te ni Shita Ore wa, Genjitsu Sekai wo mo "
                            "Musou Suru\uFF1A Level Up wa Jinsei wo Kaeta Special.mkv")),
          "Isekai de Cheat Skill wo Te ni Shita Ore wa, Genjitsu Sekai wo mo Musou Suru\uFF1A "
          "Level Up wa Jinsei wo Kaeta Special",
          "a full-width colon should stay in the title");
  require(lookupTitle(parse("[Group] Title (TV Special) [1080p].mkv")), "Title Special",
          "a type should be found after TV");
  require(lookupTitle(parse("Special A - 05.mkv")), "Special A",
          "a type can be a part of the title");

  require(lastCandidate("Title Special.mkv"), "Title +special",
          "a special can be listed with the title of its series");
  require(lastCandidate("[Group] Title - 01 (OVA) [1080p].mkv"), "Title +movie +ova +special",
          "an OVA should not be counted as an episode of the series");
  require(lastCandidate("[Group] Title OVA - 01 [1080p].mkv"), "Title +ova",
          "an OVA should not be taken for a special with the title of the series");
  require(lastCandidate("[Group] Title - 05 [ONA][1080p].mkv"), "Title", "an ONA can be a series");
  require(lastCandidate("Special A - 05.mkv"), "Special A",
          "a series with a type in its name is still a series");
  require(lastCandidate("[Group] Title - S00E01 [1080p].mkv"), "Title +movie +ova +special",
          "a special without a type should not be looked up as the series");
  require(lastCandidate("[Group] Title S2 - 05 [1080p].mkv"), "Title Season 2",
          "a later season should not fall back to the first one");

  // Anime that share their title are told apart by the year.
  require(allCandidates("[Group] Title (2011) - 05 [1080p].mkv"),
          "Title (2011) | Title <2011> | Title <2011>",
          "the year should be looked up with the title");
  require(allCandidates("Title (2019) - S02E05.mkv"),
          "Title (2019) Season 2 | Title Season 2 | Title Season 2",
          "the year and the title alone should not find the first season of a sequel");

  // Some titles are taken for more than a title.
  require(allCandidates("[Group] Film Part 1 - Name [1080p].mkv"), "Film | Film Part 1 - Name",
          "a film should be looked up with its part and name");
  require(allCandidates("[Group] Title 2 (2014) [BD 1080p]"), "Title 2 <2014> #",
          "the number of a whole season should not be taken for an episode");
  require(allCandidates("[Group] Title - 05 [1080p]"), "Title | Title | Title - 05 #",
          "the number of an episode should not come first as a part of the title");
  require(allCandidates("[Group] Title Final Season - 05 [1080p].mkv"),
          "Title Final Season | Title Final Season | Title Final Season - 05 #",
          "a technical word in the title should not end it");

  // The words that stand for an opening can be in a title as well.
  require(isValidEpisodeType(parse("[Group] Title Makes Me OP at Level 1 - 05 [1080p].mkv")) ? "yes"
                                                                                             : "no",
          "yes", "a word in the title should not make an opening of the episode");
  require(isValidEpisodeType(parse("[Group] Title - NCOP1 [1080p].mkv")) ? "yes" : "no", "no",
          "an opening should not be taken for an episode");

  // Seasons can differ only in the punctuation of their title.
  const auto distance = [](const std::string& a, const std::string& b) {
    return std::to_string(punctuationDistance(titlePunctuation(a), titlePunctuation(b)));
  };
  require(distance("K-ON!!", "K-ON!!"), "0", "the same title should have no distance");
  require(distance("K-ON!", "K-ON!!"), "1", "an exclamation mark should count");
  require(distance("Title: Name \u266D", "Title Name \u266D"), "1",
          "a left out colon should count once");
  require(distance("Title: Name", "Title Name \u266D"), "2",
          "another character should count more than a left out one");
  require(distance("The Title (TV)", "title"), "0", "words should not count");

  // A redirection replaces the episode, which should not move it before the part.
  auto redirected = parse("[Group] Title Part 2 - 14 [1080p].mkv");
  redirected.setEpisodeNumberRange({2, 2});
  require(lookupTitle(redirected), "Title Part 2", "a redirected episode should keep its part");

  return EXIT_SUCCESS;
}
