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

#include <QString>
#include <cstdlib>
#include <iostream>

#include "base/string.hpp"

using namespace Qt::StringLiterals;

namespace {

void require(const QString& input, const QString& expected) {
  QString text = input;
  removeHtmlTags(text);
  if (text == expected) return;
  std::cerr << "removeHtmlTags(\"" << input.toStdString() << "\") gave \"" << text.toStdString()
            << "\", expected \"" << expected.toStdString() << "\"\n";
  std::exit(EXIT_FAILURE);
}

}  // namespace

int main() {
  require(u"<i>Bold</i> move<br>"_s, u"Bold move"_s);
  require(u"a <a href=\"https://anilist.co/anime/4382/\">28-episode</a> series"_s,
          u"a 28-episode series"_s);
  require(u"<BR>Upper<I>case</I>"_s, u"Uppercase"_s);
  require(u"line<br />break"_s, u"linebreak"_s);
  require(u"no tags at all"_s, u"no tags at all"_s);
  return EXIT_SUCCESS;
}
