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

#include <QSqlDatabase>
#include <QString>

namespace anime {

// The list entries used to be keyed on the ID that the service gives them. It is 0 for an entry
// that is not sent yet, and for every entry of MyAnimeList, which has no such ID. Each of those
// took the place of the one before, and only one was left.
//
// Moves the entries to a table that is keyed on the anime, as made by `createTable`. Does nothing
// when that is done already. Returns false and leaves the old table as it was if it fails.
bool keyEntriesOnAnime(QSqlDatabase db, const QString& createTable);

}  // namespace anime
