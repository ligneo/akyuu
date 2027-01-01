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

#include "episode_button_layout.hpp"

#include <algorithm>

#include "media/anime_list.hpp"

namespace gui {

int EpisodeButtonLayout::stepAt(const QPoint& pos) const {
  if (minus.contains(pos)) return -1;
  if (plus.contains(pos)) return 1;
  return 0;
}

EpisodeButtonLayout episodeButtonLayout(const QRect& bar, const anime::list::Entry& entry,
                                        const int episodeCount) {
  using anime::list::Status;

  const EpisodeButtonLayout none{.bar = bar};
  if (entry.pending_delete) return none;
  if (entry.status == Status::NotInList || entry.status == Status::Dropped) return none;
  if (entry.status == Status::Completed && !entry.rewatching) return none;

  // A bar that is too narrow keeps its numbers rather than the buttons
  const int size = bar.height();
  const int room = size + std::max(3, size / 4);
  if (bar.isEmpty() || bar.width() < room * 2 + size * 3) return none;

  EpisodeButtonLayout layout{.bar = bar.adjusted(room, 0, -room, 0)};
  if (entry.watched_episodes > 0) {
    layout.minus = QRect{bar.left(), bar.top(), size, size};
  }
  if (episodeCount < 1 || entry.watched_episodes < episodeCount) {
    layout.plus = QRect{bar.right() - size + 1, bar.top(), size, size};
  }
  return layout;
}

}  // namespace gui
