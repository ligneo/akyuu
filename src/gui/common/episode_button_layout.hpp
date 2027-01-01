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

#pragma once

#include <QPoint>
#include <QRect>

namespace anime::list {
struct Entry;
}

namespace gui {

// Where the - and + buttons of a progress bar are, and what they leave of the bar. A button that is
// not shown has no rectangle.
struct EpisodeButtonLayout {
  QRect bar{};
  QRect minus{};
  QRect plus{};

  // -1 or 1 on a button, and 0 anywhere else
  int stepAt(const QPoint& pos) const;
};

// The buttons are at the two ends, as in v1, with the bar between them rather than under them, so
// that it keeps its shape and the watched part its whole length. A dropped anime has none, and
// neither does a completed one unless it is being rewatched. There is no - before the first
// episode, and no + after the last one when the episode count is known. Their room is kept all the
// same, or the bar would change its length with the first and the last episode.
EpisodeButtonLayout episodeButtonLayout(const QRect& bar, const anime::list::Entry& entry,
                                        const int episodeCount);

}  // namespace gui
