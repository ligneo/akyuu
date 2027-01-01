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

#include <QFileInfo>
#include <anitomy.hpp>
#include <string>
#include <string_view>
#include <vector>

#include "media/anime.hpp"

namespace track {
class Episode;
}

namespace track::recognition {

Episode parse(std::string_view input, const anitomy::Options options = {});
Episode parseFileInfo(const QFileInfo& info, const anitomy::Options options = {});

// The title of the series that the episode is from, with a later season and part appended
std::string seriesTitle(const Episode& episode);

// The title that is looked up for an episode, with the season and the type of sequels appended
std::string lookupTitle(const Episode& episode);

struct TitleCandidate {
  std::string title;
  std::vector<anime::Type> types{};  // what the entry has to be, or empty for anything
  int year = 0;                      // when the entry has to have aired, or 0 for anytime
  bool hasNumber = false;            // whether what looks like an episode number is a part of it
};

// The titles that an episode can be listed as, in the order to look them up
std::vector<TitleCandidate> titleCandidates(const Episode& episode);

// Whether the element was found in the title, which then still has it (e.g. `Special A`)
bool isInTitle(const Episode& episode, const anitomy::Element& element);

// Whether the episode is numbered among the specials of a series (e.g. `Title S00E02`)
bool isSpecialSeason(const Episode& episode);

int identify(Episode& episode);

bool isVideoFile(const Episode& episode);

}  // namespace track::recognition
