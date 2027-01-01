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

#include "media.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "akyuu/settings.hpp"
#include "base/log.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "track/episode.hpp"
#include "track/episode_compare.hpp"
#include "track/media_candidates.hpp"
#include "track/media_player.hpp"
#include "track/media_stream.hpp"
#ifdef Q_OS_LINUX
#include "track/media_focus.hpp"
#endif
#include "track/recognition.hpp"

namespace track::media {

namespace {

struct MediaFields {
  std::string file;
  std::string title;
  std::string url;
};

bool isVideoFile(const std::string& path) {
  const auto fileName = QFileInfo{QString::fromStdString(path)}.fileName();
  return track::recognition::isVideoFile(track::recognition::parse(fileName.toStdString()));
}

// Players may keep other files open as well (e.g. caches, databases)
bool isRelevant(const anisthesia::MediaInfo& information) {
  if (information.type != anisthesia::MediaInfoType::File) return true;
  return isVideoFile(information.value) || isAudioFile(information.value);
}

MediaFields extractMediaFields(const anisthesia::Media& media) {
  MediaFields fields;

  for (const auto& information : media.information) {
    switch (information.type) {
      case anisthesia::MediaInfoType::File:
        if (fields.file.empty() && isVideoFile(information.value)) fields.file = information.value;
        break;
      case anisthesia::MediaInfoType::Url:
        fields.url = information.value;
        break;
      case anisthesia::MediaInfoType::Title:
        if (fields.title.empty()) fields.title = information.value;
        break;
      case anisthesia::MediaInfoType::Unknown:
        // Always prefer window title over page title reported via UI Automation.
        fields.title = information.value;
        break;
      case anisthesia::MediaInfoType::Tab:
        break;
    }
  }

  return fields;
}

std::optional<Episode> resolveEpisode(const MediaFields& fields, const bool webBrowser) {
  if (!fields.file.empty()) {
    const QFileInfo fileInfo{QString::fromStdString(fields.file)};
    auto episode = track::recognition::parseFileInfo(fileInfo);

    if (!track::recognition::isVideoFile(episode)) return std::nullopt;

    return episode;
  }

  auto value = fields.title;

  if (value.empty()) return std::nullopt;

  if (webBrowser || !fields.url.empty()) {
    const auto title = webBrowser
                           ? track::recognition::titleFromBrowserMedia(fields.url, value)
                           : track::recognition::titleFromStreamingProvider(fields.url, value);
    if (!title) return std::nullopt;

    value = *title;
  }

  auto episode = track::recognition::parse(value);
  if (webBrowser && fields.url.empty() && !episode.contains(anitomy::ElementKind::Episode)) {
    return std::nullopt;
  }

  return episode;
}

}  // namespace

Detection::Detection(QObject* parent) : QObject(parent) {
  pollTimer_ = new QTimer(this);
  connect(pollTimer_, &QTimer::timeout, this, &Detection::poll);
}

const std::optional<Episode> Detection::getCurrentEpisode() const {
  return currentEpisode_;
}

const std::optional<std::string> Detection::getCurrentFile() const {
  if (!currentMedia_) return std::nullopt;

  auto file = extractMediaFields(*currentMedia_).file;
  if (file.empty()) return std::nullopt;

  return file;
}

const std::optional<Detection::media_t> Detection::getCurrentMedia() const {
  return currentMedia_;
}

const std::optional<Detection::player_t> Detection::getCurrentPlayer() const {
  return currentPlayer_;
}

bool Detection::init() {
  if (!parsePlayersData(players_)) {
    return false;
  }

  setEnabled(akyuu::settings.mediaDetectionEnabled());

  return true;
}

// v1's `program/general/enablerecognition`: detection can be turned off without quitting.
void Detection::setEnabled(const bool enabled) {
  if (enabled) {
    pollTimer_->start(akyuu::settings.mediaDetectionInterval());
  } else {
    pollTimer_->stop();
    reset();
  }
  emit enabledChanged(enabled);
}

void Detection::poll() {
  const auto players = getEnabledPlayers(players_);

  std::vector<anisthesia::Result> results;
  if (!anisthesia::GetResults(players, isRelevant, results)) {
    results.clear();
  }
  // Results that cannot be an episode (e.g. a browser tab that is not on a streaming site) are
  // passed over rather than hiding the ones behind them.
  for (auto& [result, media] : orderCandidates(results, currentPlayerId_, currentMedia_)) {
    const auto fields = extractMediaFields(media);
    auto episode =
        resolveEpisode(fields, result->player.type == anisthesia::PlayerType::WebBrowser);
    if (!episode) continue;

    // An anime picked by hand holds for as long as the same media plays. It is saved as a title of
    // the anime as well, but identifying it again could still end up elsewhere, and the choice
    // would then be undone at the next poll.
    const auto mediaKey = fields.file.empty() ? fields.title : fields.file;
    if (manualMatch_ && manualMatch_->mediaKey != mediaKey) manualMatch_.reset();

    const auto animeId =
        manualMatch_ ? manualMatch_->animeId : track::recognition::identify(*episode);
    episode->setAnimeId(animeId);

    if (result->player.type == anisthesia::PlayerType::WebBrowser &&
        !episode->contains(anitomy::ElementKind::Episode)) {
      const auto* item = anime::db.item(animeId);
      if (!item || item->episode_count != 1) continue;
    }

    const auto previousFile = getCurrentFile();
    currentPlayer_ = result->player;
    currentMedia_ = std::move(media);
    currentPlayerId_ = result->id;

    if (hasEpisodeChanged(currentEpisode_, *episode) || previousFile != getCurrentFile()) {
      currentEpisode_ = episode;
      qDebug() << "Detected episode:" << animeId
               << QString::fromStdString(episode->element(anitomy::ElementKind::Episode));
      emit currentEpisodeChanged(episode);
    }
    return;
  }

  // The episode goes on in its tab while another one is selected, as in v1
  if (isMediaIdentified() && currentMedia_) {
    const auto title = extractMediaFields(*currentMedia_).title;
    const bool isOpen = std::ranges::any_of(results, [&](const anisthesia::Result& result) {
      return result.id == currentPlayerId_ && hasTab(result, title);
    });
    if (isOpen) return;
  }

  reset();
}

bool Detection::isPlayerFocused() const {
#ifdef Q_OS_WINDOWS
  const auto window = reinterpret_cast<std::uintptr_t>(GetForegroundWindow());
  return currentPlayerId_.window && currentPlayerId_.window == window;
#elif defined(Q_OS_LINUX)
  const auto processId = getFocusedProcessId();
  return !processId || *processId == currentPlayerId_.process;  // assume focused if we can't tell
#else
  return true;  // no way to tell yet
#endif
}

bool Detection::isPlayerPaused() const {
  return currentMedia_ && isPaused(*currentMedia_);
}

bool Detection::isMediaIdentified() const {
  return currentEpisode_.has_value() && currentEpisode_->animeId() != anime::kUnknownId;
}

void Detection::setCurrentEpisodeAnimeId(int animeId) {
  if (!currentEpisode_ || !currentMedia_) return;

  const auto fields = extractMediaFields(*currentMedia_);
  manualMatch_ = ManualMatch{
      .mediaKey = fields.file.empty() ? fields.title : fields.file,
      .animeId = animeId,
  };

  currentEpisode_->setAnimeId(animeId);
  emit currentEpisodeChanged(currentEpisode_);
}

void Detection::reset() {
  manualMatch_.reset();
  currentPlayer_.reset();
  currentMedia_.reset();
  currentPlayerId_ = {};

  if (currentEpisode_) {
    currentEpisode_.reset();
    emit currentEpisodeChanged(std::nullopt);
  }
}

}  // namespace track::media
