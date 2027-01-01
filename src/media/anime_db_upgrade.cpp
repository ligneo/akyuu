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

#include "anime_db_upgrade.hpp"

#include <QSqlIndex>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStringList>
#include <algorithm>

using namespace Qt::StringLiterals;

namespace anime {

bool keyEntriesOnAnime(QSqlDatabase db, const QString& createTable) {
  const auto table = u"anime_list"_s;
  const auto oldTable = u"anime_list_old"_s;

  if (!db.tables().contains(table)) return true;
  if (db.primaryIndex(table).contains(u"media_id"_s)) return true;

  const auto record = db.record(table);
  QStringList names;
  for (int i = 0; i < record.count(); ++i) {
    names.append(record.fieldName(i));
  }
  const auto columns = names.join(u", "_s);

  const QStringList statements{
      u"ALTER TABLE %1 RENAME TO %2"_s.arg(table, oldTable),
      createTable,
      // An anime that was added and then sent has two rows, one of them with an ID of 0. The last
      // one is kept, which is also the one that was read.
      u"INSERT OR REPLACE INTO %1(%2) SELECT %2 FROM %3 ORDER BY id"_s.arg(table, columns,
                                                                           oldTable),
      u"DROP TABLE %1"_s.arg(oldTable),
  };

  if (!db.transaction()) return false;

  const bool isDone = std::ranges::all_of(statements, [&db](const QString& statement) {
    QSqlQuery q{db};
    return q.exec(statement);
  });

  if (isDone && db.commit()) return true;
  db.rollback();
  return false;
}

}  // namespace anime
