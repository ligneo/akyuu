/**
 * Akyuu
 * Copyright (C) 2027, cenky <cenkkgl@gmail.com>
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

#include <QDateTime>
#include <QFile>
#include <QTemporaryDir>
#include <cstdlib>
#include <iostream>

#include "compat/anime.hpp"
#include "compat/history.hpp"

namespace {

void require(const bool condition, const char* message) {
  if (condition) return;
  std::cerr << message << '\n';
  std::exit(EXIT_FAILURE);
}

std::string write(const QTemporaryDir& dir, const QString& name, const QByteArray& content) {
  const auto path = dir.filePath(name);
  QFile file{path};
  require(file.open(QIODevice::WriteOnly), "the file should open");
  file.write(content);
  return path.toStdString();
}

// An anime of v1 has the IDs of several services, which are different numbers
void animeIdsAreOfTheSelectedService(const QTemporaryDir& dir) {
  const auto path = write(dir, "anime.xml", R"(<?xml version="1.0"?>
<meta><version>1.4.0</version></meta>
<database>
  <anime>
    <id name="myanimelist">11061</id>
    <id name="kitsu">6448</id>
    <id name="anilist">11062</id>
    <source>anilist</source>
    <title><![CDATA[Hunter x Hunter (2011)]]></title>
  </anime>
  <anime>
    <id name="anilist">21</id>
    <title><![CDATA[One Piece]]></title>
  </anime>
</database>
)");

  const auto mal = compat::v1::readAnimeDatabase(path, "myanimelist");
  require(mal.size() == 1, "an anime without an ID of the service should be left out");
  require(mal.front().id == 11061, "the ID of MyAnimeList should be read");
  require(mal.front().titles.romaji == "Hunter x Hunter (2011)", "the title should be read");

  const auto kitsu = compat::v1::readAnimeDatabase(path, "kitsu");
  require(kitsu.size() == 1 && kitsu.front().id == 6448, "the ID of Kitsu should be read");

  const auto anilist = compat::v1::readAnimeDatabase(path, "anilist");
  require(anilist.size() == 2, "both anime should be read for AniList");
  require(anilist[0].id == 11062 && anilist[1].id == 21, "the IDs of AniList should be read");
}

// What waited in the queue of v1 was not watched at the time of the import
void queueItemsKeepTheirTime(const QTemporaryDir& dir) {
  const auto path = write(dir, "history.xml", R"(<?xml version="1.0"?>
<meta><version>1.4.0</version></meta>
<history>
  <queue>
    <item anime_id="21" mode="update" time="2025-03-04 21:15:30" episode="5"/>
    <item anime_id="22" mode="delete"/>
  </queue>
</history>
)");

  const auto items = compat::v1::readQueue(path);
  require(items.size() == 2, "both items should be read");

  const QDateTime expected{QDate{2025, 3, 4}, QTime{21, 15, 30}};
  require(items[0].time == expected.toSecsSinceEpoch(), "the time of the change should be kept");
  require(items[0].episode == 5, "the episode should be read");
  require(items[1].time == 0, "an item without a time should say so");
  require(items[1].delete_entry, "the removal should be read");
}

}  // namespace

int main() {
  const QTemporaryDir dir;
  require(dir.isValid(), "there should be a folder for the test");

  animeIdsAreOfTheSelectedService(dir);
  queueItemsKeepTheirTime(dir);

  return EXIT_SUCCESS;
}
