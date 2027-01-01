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

#include "media/anime_db_upgrade.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QSqlIndex>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStringList>
#include <QVariant>
#include <cstdlib>
#include <iostream>

using namespace Qt::StringLiterals;

namespace {

void require(const bool condition, const char* message) {
  if (condition) return;
  std::cerr << message << '\n';
  std::exit(EXIT_FAILURE);
}

QString sql(const QString& name) {
  QFile file{u":/sql/%1.sql"_s.arg(name)};
  require(file.open(QIODevice::ReadOnly), "the SQL should be in the resources");
  return QString::fromUtf8(file.readAll());
}

// As it was up to 0.7.0
const auto kOldTable =
    uR"(CREATE TABLE anime_list(
  id INTEGER PRIMARY KEY,
  media_id INTEGER NOT NULL,
  progress INTEGER,
  date_start TEXT,
  date_end TEXT,
  score INTEGER,
  status INTEGER,
  private INTEGER,
  rewatched_times INTEGER,
  rewatching INTEGER,
  rewatching_ep INTEGER,
  notes TEXT,
  last_updated TEXT,
  pending_delete INTEGER NOT NULL DEFAULT 0,
  FOREIGN KEY (media_id) REFERENCES media (id)
))"_s;

class TestDatabase final {
public:
  TestDatabase() : db{QSqlDatabase::addDatabase(u"QSQLITE"_s, QString::number(++count_))} {
    db.setDatabaseName(u":memory:"_s);
    require(db.open(), "an in-memory database should open");
  }

  void exec(const QString& statement) {
    QSqlQuery q{db};
    require(q.exec(statement), qPrintable(statement));
  }

  void insert(const qint64 id, const int animeId, const int progress) {
    QSqlQuery q{db};
    require(q.prepare(sql(u"insertAnimeList"_s)), "the insert should fit the table");
    q.bindValue(u":id"_s, id);
    q.bindValue(u":media_id"_s, animeId);
    q.bindValue(u":progress"_s, progress);
    q.bindValue(u":notes"_s, u"note %1"_s.arg(animeId));
    q.bindValue(u":pending_delete"_s, 0);
    require(q.exec(), "an entry should be written");
  }

  QString rows() {
    QSqlQuery q{db};
    require(q.exec(u"SELECT media_id, id, progress, notes FROM anime_list ORDER BY media_id"_s),
            "the entries should be read");
    QStringList rows;
    while (q.next()) {
      rows.append(u"%1:%2:%3:%4"_s.arg(q.value(0).toString(), q.value(1).toString(),
                                       q.value(2).toString(), q.value(3).toString()));
    }
    return rows.join(u"|"_s);
  }

  bool upgrade(const QString& createTable = sql(u"createAnimeList"_s)) {
    return anime::keyEntriesOnAnime(db, createTable);
  }

  bool isKeyedOnAnime() const {
    return db.primaryIndex(u"anime_list"_s).contains(u"media_id"_s);
  }

  QSqlDatabase db;

private:
  // Every test has a connection of its own
  inline static int count_ = 0;
};

}  // namespace

int main(int argc, char* argv[]) {
  const QCoreApplication app(argc, argv);

  {
    // MyAnimeList gives its entries no ID
    TestDatabase test;
    test.exec(sql(u"createAnimeList"_s));
    for (const int animeId : {1, 5, 9}) test.insert(0, animeId, animeId + 1);
    require(test.rows() == u"1:0:2:note 1|5:0:6:note 5|9:0:10:note 9"_s,
            "entries without an ID should not replace each other");
    test.insert(0, 5, 7);
    require(test.rows() == u"1:0:2:note 1|5:0:7:note 5|9:0:10:note 9"_s,
            "an entry should be updated in its place");
  }

  {
    TestDatabase test;
    test.exec(kOldTable);
    for (const int animeId : {1, 5}) test.insert(0, animeId, 3);
    require(test.rows() == u"5:0:3:note 5"_s, "the old table should have had the error");

    // Added to the list, and then sent
    test.insert(0, 20, 1);
    test.insert(700, 20, 2);
    test.insert(900, 3, 12);
    test.insert(800, 4, 0);
    const auto expected = u"3:900:12:note 3|4:800:0:note 4|20:700:2:note 20"_s;

    require(test.upgrade(), "an old table should be upgraded");
    require(test.isKeyedOnAnime(), "the new table should be keyed on the anime");
    require(test.rows() == expected, "every anime should keep its entry and its ID");
    require(!test.db.tables().contains(u"anime_list_old"_s), "the old table should be gone");

    require(test.upgrade(), "a new table should be left alone");
    require(test.rows() == expected, "a second upgrade should change nothing");
  }

  {
    // Neither half an upgrade nor an empty list may be left behind
    TestDatabase test;
    test.exec(kOldTable);
    test.insert(700, 20, 2);
    require(!test.upgrade(u"CREATE TABLE anime_list(media_id INTEGER PRIMARY KEY)"_s),
            "a table without the columns should fail the upgrade");
    require(test.rows() == u"20:700:2:note 20"_s, "a failed upgrade should keep the entries");
    require(!test.isKeyedOnAnime(), "a failed upgrade should keep the old table");
    require(!test.upgrade(QString{}), "a missing statement should fail the upgrade");
    require(test.rows() == u"20:700:2:note 20"_s, "a missing statement should keep the entries");
  }

  {
    TestDatabase test;
    require(test.upgrade(), "a database without a list should be left alone");
  }

  return EXIT_SUCCESS;
}
