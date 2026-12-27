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

#include "gui/common/episode_button_layout.hpp"
#include "media/anime_list.hpp"

namespace {

using anime::list::Entry;
using anime::list::Status;

void require(const bool condition, const char* message) {
  if (condition) return;
  std::cerr << message << '\n';
  std::exit(EXIT_FAILURE);
}

void requireButtons(const Entry& entry, const int episodeCount, const bool minus, const bool plus,
                    const char* message) {
  const auto layout = gui::episodeButtonLayout(QRect{100, 50, 200, 18}, entry, episodeCount);
  require(!layout.minus.isEmpty() == minus, message);
  require(!layout.plus.isEmpty() == plus, message);
}

}  // namespace

int main() {
  requireButtons({.watched_episodes = 5, .status = Status::Watching}, 12, true, true,
                 "a series being watched should have both buttons");
  requireButtons({.watched_episodes = 0, .status = Status::PlanToWatch}, 12, false, true,
                 "nothing watched should leave only the plus");
  requireButtons({.watched_episodes = 12, .status = Status::Watching}, 12, true, false,
                 "the last episode should leave only the minus");
  requireButtons({.watched_episodes = 40, .status = Status::OnHold}, 0, true, true,
                 "an unknown episode count should not limit the plus");
  requireButtons({.watched_episodes = 5, .status = Status::Dropped}, 12, false, false,
                 "a dropped series should have no buttons");
  requireButtons({.watched_episodes = 12, .status = Status::Completed}, 12, false, false,
                 "a completed series should have no buttons");
  requireButtons({.watched_episodes = 3, .status = Status::Completed, .rewatching = true}, 12, true,
                 true, "a completed series being rewatched should have both buttons");
  requireButtons({.watched_episodes = 5, .status = Status::NotInList}, 12, false, false,
                 "an anime that is not in the list should have no buttons");
  requireButtons({.watched_episodes = 5, .status = Status::Watching, .pending_delete = true}, 12,
                 false, false, "an anime being removed should have no buttons");

  // Squares at the two ends of the bar, inside it
  const Entry entry{.watched_episodes = 5, .status = Status::Watching};
  const QRect bar{100, 50, 200, 18};
  const auto layout = gui::episodeButtonLayout(bar, entry, 12);
  require(layout.minus == QRect(100, 50, 18, 18), "the minus should be at the left end");
  require(layout.plus == QRect(282, 50, 18, 18), "the plus should be at the right end");
  require(bar.contains(layout.minus) && bar.contains(layout.plus), "both should be in the bar");

  require(layout.stepAt({100, 50}) == -1, "the first pixel should be on the minus");
  require(layout.stepAt({117, 67}) == -1, "the last pixel of the minus should be on it");
  require(layout.stepAt({118, 58}) == 0, "the bar next to the minus should not be on it");
  require(layout.stepAt({200, 58}) == 0, "the middle of the bar should be on neither");
  require(layout.stepAt({281, 58}) == 0, "the bar next to the plus should not be on it");
  require(layout.stepAt({299, 58}) == 1, "the last pixel should be on the plus");
  require(layout.stepAt({300, 58}) == 0, "past the bar should be on neither");
  require(gui::EpisodeButtonLayout{}.stepAt({0, 0}) == 0, "hidden buttons should not be hit");

  // Too narrow for the numbers and the buttons, and a hidden column
  require(gui::episodeButtonLayout({0, 0, 60, 18}, entry, 12).plus.isEmpty(),
          "a narrow bar should have no buttons");
  require(gui::episodeButtonLayout({}, entry, 12).plus.isEmpty(),
          "a hidden bar should have no buttons");

  return EXIT_SUCCESS;
}
