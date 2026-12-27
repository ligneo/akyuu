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
#include <QStringList>
#include <optional>

#include "media/anime.hpp"

namespace gui {

// A text to look for in titles, without the differences in case, width and punctuation that titles
// have between a file name and the services (e.g. the full-width colon that file names have on
// Windows in place of `:`).
class TitleFilter final {
public:
  TitleFilter() = default;
  explicit TitleFilter(const QString& text);

  bool isEmpty() const;
  bool matches(const anime::Details& item) const;

private:
  bool hasWords(const anime::Details& item, const QStringList& words) const;

  QString text_;
  QStringList words_;
  QStringList wordsWithoutType_;
  std::optional<anime::Type> type_;
};

// The text without the type of the entry at its end (e.g. `Title Special`, `Title (TV Special)`).
// Services do not agree on whether the type is a part of the title.
QString withoutEntryType(const QString& text);

}  // namespace gui
