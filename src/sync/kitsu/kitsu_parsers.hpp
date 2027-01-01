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

#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <optional>

class QJsonValue;

namespace anime {
enum class AgeRating;
enum class Status;
enum class Type;
struct Details;
}  // namespace anime

namespace anime::list {
enum class Status;
struct Entry;
}  // namespace anime::list

namespace services::kitsu {

anime::AgeRating parseAgeRating(const QString& value);
float parseScore(const QString& value);
float fromScore(float value);
anime::Status parseStatus(const QString& value);
anime::Type parseType(const QString& value);
QString parseListDate(const QString& value);
QString fromListDate(const QString& value);
std::time_t parseListLastUpdated(const QString& value);
anime::list::Status parseListStatus(const QString& value);
QString fromListStatus(const anime::list::Status value);

// The resources that come with a list of anime, where nothing but the relationships of an anime
// says which ones are its own
class IncludedResources {
public:
  explicit IncludedResources(const QJsonArray& included);

  QJsonArray categoriesAndProducers(const QJsonValue& anime) const;

private:
  QList<QJsonObject> related(const QJsonValue& resource, const QString& relationship) const;

  QHash<QString, QJsonObject> resources_;
};

std::optional<anime::Details> parseAnime(const QJsonValue& data, const QJsonArray& included = {});
std::optional<anime::list::Entry> parseListEntry(const QJsonValue& json, const int animeId);

}  // namespace services::kitsu
