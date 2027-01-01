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

#include <QString>

#include "track/episode.hpp"

namespace share::http {

// v1 posts what is playing to an address of the user's choosing, with a format string that names
// the fields. The same variables and functions are understood here.
// `status` is what has happened to the episode: `playing`, `stopped` or `updated`, when the list
// was updated for it.
void announce(const track::Episode& episode, const QString& status);

// Shares even when the channel is turned off: v1 does that when asked from the menu.
void announceNow(const track::Episode& episode);

}  // namespace share::http
