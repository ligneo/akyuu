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

#include "string.hpp"

#include <QHash>
#include <QRegularExpression>
#include <nstd/string.hpp>
#include <ranges>

int compareStrings(const std::string_view a, const std::string_view b,
                   Qt::CaseSensitivity caseSensitivity) {
  return QString::fromUtf8(a).compare(QString::fromUtf8(b), caseSensitivity);
}

void decodeHtmlEntities(QString& str) {
  static const QHash<QString, char16_t> names{
      {u"amp"_s, u'&'},        {u"lt"_s, u'<'},          {u"gt"_s, u'>'},
      {u"quot"_s, u'"'},       {u"apos"_s, u'\''},       {u"nbsp"_s, u'\u00A0'},
      {u"ndash"_s, u'\u2013'}, {u"mdash"_s, u'\u2014'},  {u"hellip"_s, u'\u2026'},
      {u"lsquo"_s, u'\u2018'}, {u"rsquo"_s, u'\u2019'},  {u"ldquo"_s, u'\u201C'},
      {u"rdquo"_s, u'\u201D'}, {u"eacute"_s, u'\u00E9'}, {u"Eacute"_s, u'\u00C9'},
  };
  static const QRegularExpression re{
      u"&(?:#(\\d{1,7})|#[xX]([0-9a-fA-F]{1,6})|([A-Za-z]{2,8}));"_s};

  // Each one is decoded once, so that `&amp;lt;` remains as the `&lt;` that was written
  qsizetype pos = 0;
  for (auto match = re.match(str); match.hasMatch(); match = re.match(str, pos)) {
    const char32_t code = match.hasCaptured(1)   ? match.capturedView(1).toUInt()
                          : match.hasCaptured(2) ? match.capturedView(2).toUInt(nullptr, 16)
                                                 : names.value(match.captured(3));
    const bool isValid = code > 0 && code <= QChar::LastValidCodePoint && !QChar::isSurrogate(code);
    const auto text = isValid ? QString::fromUcs4(&code, 1) : match.captured();
    str.replace(match.capturedStart(), match.capturedLength(), text);
    pos = match.capturedStart() + text.size();
  }
}

QString joinStrings(const std::vector<std::string>& list, QString placeholder) {
  if (list.empty()) return placeholder;
  return QString::fromStdString(nstd::join(list, ", "));
}

void removeHtmlTags(QString& str) {
  // Any tag, with or without attributes and in either case (AniList links other entries with
  // `<a href="...">`)
  static const QRegularExpression re{"<[^<>]+>"};
  str.remove(re);
}

QString& replaceWholeWord(QString& str, const QString& before, const QString& after) {
  static constexpr auto is_boundary = [](const QChar& c) { return c.isSpace() || c.isPunct(); };

  const auto is_whole_word = [&str, &before](qsizetype pos) {
    if (pos == 0 || is_boundary(str.at(pos - 1))) {
      const qsizetype pos_end = pos + before.size();
      if (pos_end >= str.size() || is_boundary(str.at(pos_end))) return true;
    }
    return false;
  };

  for (auto pos = str.indexOf(before); pos != -1; pos = str.indexOf(before, pos)) {
    if (!is_whole_word(pos)) {
      pos += before.size();
    } else {
      str.replace(pos, before.size(), after);
      pos += after.size();
    }
  }

  return str;
}

[[nodiscard]] int toInt(const std::string& value) {
  return QString::fromStdString(value).toInt();
};

[[nodiscard]] std::string toStdString(const QString& s) {
  return s.toStdString();
}

std::vector<std::string> toVector(const QStringList& list) {
  return list | std::views::transform(toStdString) | std::ranges::to<std::vector>();
}
