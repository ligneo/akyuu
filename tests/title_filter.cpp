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

#include "gui/utils/title_filter.hpp"

#include <cstdlib>
#include <iostream>

using namespace Qt::Literals::StringLiterals;

namespace {

// Two entries with the same title on AniList
const std::string kTitle =
    "Isekai de Cheat Skill wo Te ni Shita Ore wa, Genjitsu Sekai wo mo Musou Suru: "
    "Level Up wa Jinsei wo Kaeta";
const QString kSearch =
    u"Isekai de Cheat Skill wo Te ni Shita Ore wa, Genjitsu Sekai wo mo Musou Suru"_s;

void require(const bool condition, const char* message) {
  if (condition) return;
  std::cerr << message << '\n';
  std::exit(EXIT_FAILURE);
}

bool matches(const anime::Details& item, const QString& text) {
  return gui::TitleFilter{text}.matches(item);
}

}  // namespace

int main() {
  using gui::withoutEntryType;

  anime::Details series{.type = anime::Type::Tv};
  series.titles.romaji = kTitle;
  anime::Details special{.type = anime::Type::Special};
  special.titles.romaji = kTitle;
  anime::Details malSpecial{.type = anime::Type::Special};
  malSpecial.titles.romaji = kTitle + " (TV Special)";

  const auto wide = kSearch + QChar{0xFF1A} + u"Level Up wa Jinsei wo Kaeta"_s;
  require(matches(series, wide), "a full-width colon should match an ordinary one");
  require(matches(series, u"cheat skill"_s), "a part of the title should match");
  require(matches(series, u"cheat  kaeta"_s), "words should match without the ones between them");
  require(!matches(series, u"cheat code"_s), "every word should be needed");
  require(matches(series, u"suru: l"_s), "punctuation in the title should still match");

  require(matches(special, wide + u" Special"_s), "a special should match without the word");
  require(matches(special, wide + u" (TV Special)"_s), "a TV special is a special");
  require(!matches(series, wide + u" Special"_s), "a series should not match as a special");
  require(!matches(special, wide + u" OVA"_s), "a special should not match as an OVA");
  require(matches(malSpecial, wide + u" Special"_s), "a type in the title should match");

  anime::Details symbols{.type = anime::Type::Tv};
  symbols.titles.romaji = "K-On!!";
  require(matches(symbols, u"!!"_s), "punctuation alone should match as it is");
  require(!matches(series, u"!!"_s), "punctuation alone should not match every title");
  require(gui::TitleFilter{}.isEmpty(), "a filter should start empty");

  require(withoutEntryType(u"Title Special"_s) == u"Title"_s, "a type should be left out");
  require(withoutEntryType(u"Title (TV Special)"_s) == u"Title"_s, "a TV special is a type");
  require(withoutEntryType(u"Title OVA "_s) == u"Title"_s, "a space at the end does not matter");
  require(withoutEntryType(u"Special A"_s) == u"Special A"_s, "a title can start with a type");
  require(withoutEntryType(u"Special"_s) == u"Special"_s, "a type alone is a title");
  require(withoutEntryType(u"Kimi no Persona"_s) == u"Kimi no Persona"_s,
          "a word that ends like a type is not one");

  return EXIT_SUCCESS;
}
