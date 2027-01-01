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

#include "anime_list_utils.hpp"

#include <QDate>
#include <ctime>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list.hpp"
#include "media/anime_utils.hpp"
#include "sync/queue.hpp"

namespace anime::list {

int lastEpisodeNumber(const Details& item, const Entry* entry, const int lastAvailable) {
  if (isFinishedAiring(item)) return item.episode_count;

  return lastEpisodeNumber(entry ? entry->watched_episodes : 0, lastAvailable,
                           item.last_aired_episode, estimateLastAiredEpisodeNumber(item));
}

float getProgressRatio(const Details* item, const Entry* entry, const int lastAvailable) {
  if (!item) return 0.0f;
  const auto watched = (entry ? entry->watched_episodes : 0);
  const auto last = lastEpisodeNumber(*item, entry, lastAvailable);
  return progressRatio(watched, estimateEpisodeCount(*item, last), last);
}

bool isInList(const Entry* entry) {
  // Pending removal counts as not being in list.
  return entry && entry->status != Status::NotInList && !entry->pending_delete;
}

Entry entryWithEpisodeWatched(const Details& item, const Entry* entry, const int number) {
  auto updated = isInList(entry) ? *entry : Entry{.anime_id = item.id};

  const bool isFinalEpisode = item.episode_count > 0 && number == item.episode_count;
  const FuzzyDate today{QDate::currentDate().toStdSysDays()};

  updated.watched_episodes = number;

  if (number == 1 && !updated.date_started) updated.date_started = today;
  if (isFinalEpisode && !updated.date_completed) updated.date_completed = today;

  if (updated.rewatching && isFinalEpisode) {
    updated.rewatching = false;
    updated.rewatched_times++;
  }

  if (isFinalEpisode) {
    updated.status = Status::Completed;
  } else if (!updated.rewatching) {
    updated.status = Status::Watching;
  }

  return updated;
}

void save(Entry entry, const std::time_t time) {
  const auto previous = db.entry(entry.anime_id);

  Fields dirty;
  if (previous && previous->pending_delete) {
    // A removed entry that is saved again is added anew. Compared with the removed one it could
    // look unchanged, which kept the removal and deleted it at the next sync. Until the removal is
    // sent the service still has the entry, so it keeps its ID and every field is sent.
    entry.id = previous->id;
    dirty = Field::Episode | Field::Score | Field::Status | Field::Rewatching |
            Field::RewatchedTimes | Field::DateStarted | Field::DateCompleted | Field::Notes;
  } else {
    const Entry baseline = previous ? *previous : Entry{.anime_id = entry.anime_id};
    if (baseline.watched_episodes != entry.watched_episodes) dirty |= Field::Episode;
    if (baseline.score != entry.score) dirty |= Field::Score;
    if (baseline.status != entry.status) dirty |= Field::Status;
    if (baseline.rewatching != entry.rewatching) dirty |= Field::Rewatching;
    if (baseline.rewatched_times != entry.rewatched_times) dirty |= Field::RewatchedTimes;
    if (baseline.date_started != entry.date_started) dirty |= Field::DateStarted;
    if (baseline.date_completed != entry.date_completed) dirty |= Field::DateCompleted;
    if (baseline.notes != entry.notes) dirty |= Field::Notes;
  }

  if (!dirty) return;

  entry.pending_delete = false;
  entry.last_updated = time;
  db.updateEntry(entry);

  if ((dirty & Field::Episode) && entry.watched_episodes > 0) {
    history.add(entry.anime_id, entry.watched_episodes, entry.last_updated);
  }

  services::queue.push(entry.anime_id, dirty);
}

void remove(const int animeId) {
  const auto entry = db.entry(animeId);
  if (!entry) return;

  auto updated = *entry;
  updated.pending_delete = true;
  updated.last_updated = std::time(nullptr);

  db.updateEntry(updated);

  services::queue.pushDelete(animeId);
}

}  // namespace anime::list
