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

void requireDecoded(const QString& input, const QString& expected) {
  QString text = input;
  decodeHtmlEntities(text);
  if (text == expected) return;
  std::cerr << "decodeHtmlEntities(\"" << input.toStdString() << "\") gave \"" << text.toStdString()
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

  requireDecoded(u"Tom &amp; Jerry &lt;3\n&quot;it&#039;s&quot; &#x41;"_s,
                 u"Tom & Jerry <3\n\"it's\" A"_s);
  requireDecoded(u"&amp;lt; stays as it was written"_s, u"&lt; stays as it was written"_s);
  requireDecoded(u"&#20845;&#36562;&#23798; &#x1F600;"_s, u"\u516D\u8ED2\u5CF6 \U0001F600"_s);
  requireDecoded(u"R&D; a & b; &unknown; &#0; &#xFFFFFF; &"_s,
                 u"R&D; a & b; &unknown; &#0; &#xFFFFFF; &"_s);

  return EXIT_SUCCESS;
}
