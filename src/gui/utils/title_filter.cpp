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

#include "title_filter.hpp"

#include <QRegularExpression>
#include <algorithm>

#include "track/recognition_normalize.hpp"

using namespace Qt::Literals::StringLiterals;

namespace gui {

namespace {

QString fold(QString text) {
  track::recognition::normalizeUnicode(text);
  for (auto& c : text) {
    if (!c.isLetterOrNumber() && !c.isSurrogate()) c = u' ';
  }
  return text.simplified();
}

QStringList splitWords(const QString& text) {
  return fold(text).split(u' ', Qt::SkipEmptyParts);
}

QRegularExpressionMatch matchEntryType(const QString& text) {
  static const QRegularExpression pattern{
      uR"([\s(\[]+(?:TV\s+)?(Specials?|SP|OVA|OAV|OAD|ONA|Movie)[)\]]*\s*$)"_s,
      QRegularExpression::CaseInsensitiveOption};
  return pattern.match(text);
}

anime::Type toEntryType(const QString& text) {
  const auto type = text.toLower();
  if (type == u"movie"_s) return anime::Type::Movie;
  if (type == u"ona"_s) return anime::Type::Ona;
  if (type.startsWith(u"sp"_s)) return anime::Type::Special;
  return anime::Type::Ova;
}

}  // namespace

TitleFilter::TitleFilter(const QString& text) : text_{text}, words_{splitWords(text)} {
  if (const auto match = matchEntryType(text); match.hasMatch()) {
    wordsWithoutType_ = splitWords(text.left(match.capturedStart()));
    type_ = toEntryType(match.captured(1));
  }
}

bool TitleFilter::isEmpty() const {
  return text_.isEmpty();
}

bool TitleFilter::matches(const anime::Details& item) const {
  if (hasWords(item, words_)) return true;

  // `Title Special` finds the special that is listed as `Title`
  return type_ && item.type == *type_ && hasWords(item, wordsWithoutType_);
}

bool TitleFilter::hasWords(const anime::Details& item, const QStringList& words) const {
  const auto matches = [this, &words](const std::string& str) {
    const auto title = QString::fromStdString(str);
    if (title.contains(text_, Qt::CaseInsensitive)) return true;
    if (words.isEmpty()) return false;

    const auto folded = fold(title);
    return std::ranges::all_of(words,
                               [&folded](const QString& word) { return folded.contains(word); });
  };

  return matches(item.titles.romaji) || matches(item.titles.english) ||
         matches(item.titles.japanese) || std::ranges::any_of(item.titles.synonyms, matches);
}

QString withoutEntryType(const QString& text) {
  const auto match = matchEntryType(text);
  if (!match.hasMatch() || match.capturedStart() == 0) return text;
  return text.left(match.capturedStart());
}

}  // namespace gui
