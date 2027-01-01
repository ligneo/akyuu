/**
 * Akyuu
 * Copyright (C) 2010-2025, Eren Okka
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
#include <string>

namespace track::recognition {

std::string normalize(std::string title);

// What `normalize()` leaves out besides spaces. It is the only difference between the titles of
// some seasons (e.g. `K-ON!` and `K-ON!!`).
QString titlePunctuation(const std::string& title);

// How many characters have to be added or removed to turn one into the other
int punctuationDistance(const QString& a, const QString& b);

void erasePunctuation(QString& str);
void normalizeOrdinalNumbers(QString& str);
void normalizeRomanNumbers(QString& str);
void normalizeSeasonNumbers(QString& str);
void normalizeUnicode(QString& str);
void transliterate(QString& str);

}  // namespace track::recognition
