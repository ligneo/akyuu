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

#include "media_candidates.hpp"

#include <QFileInfo>
#include <QSet>
#include <algorithm>
#include <string_view>
#include <tuple>

using namespace Qt::Literals::StringLiterals;

namespace track::media {

namespace {

bool isSession(const anisthesia::Media& media) {
  return media.state != anisthesia::MediaState::Unknown || media.information.size() > 1;
}

bool isSameMedia(const anisthesia::Media& a, const anisthesia::Media& b) {
  return std::ranges::equal(a.information, b.information, [](const auto& x, const auto& y) {
    return x.type == y.type && x.value == y.value;
  });
}

bool hasUrl(const anisthesia::Media& media) {
  return std::ranges::contains(media.information, anisthesia::MediaInfoType::Url,
                               &anisthesia::MediaInfo::type);
}

// A media player that has audio files open and no video is playing music
bool isPlayingMusic(const anisthesia::Result& result) {
  if (result.player.type == anisthesia::PlayerType::WebBrowser) return false;

  bool audio = false;
  for (const auto& media : result.media) {
    for (const auto& information : media.information) {
      if (information.type != anisthesia::MediaInfoType::File) continue;
      if (!isAudioFile(information.value)) return false;
      audio = true;
    }
  }
  return audio;
}

}  // namespace

std::vector<anisthesia::Media> splitMedia(const anisthesia::Result& result) {
  std::vector<anisthesia::Media> candidates;
  std::optional<size_t> merged;

  for (const auto& media : result.media) {
    if (isSession(media)) {
      candidates.push_back(media);
      continue;
    }
    if (!merged) {
      merged = candidates.size();
      candidates.emplace_back();
    }
    candidates[*merged].information.append_range(media.information);
  }

  return candidates;
}

bool isPaused(const anisthesia::Media& media) {
  return media.state == anisthesia::MediaState::Paused;
}

bool isAudioFile(const std::string& path) {
  static const QSet<QString> extensions{
      u"aac"_s,  u"ac3"_s, u"aiff"_s, u"alac"_s, u"ape"_s, u"dts"_s, u"flac"_s,
      u"m4a"_s,  u"mka"_s, u"mp2"_s,  u"mp3"_s,  u"mpc"_s, u"oga"_s, u"ogg"_s,
      u"opus"_s, u"tak"_s, u"tta"_s,  u"wav"_s,  u"wma"_s, u"wv"_s,
  };
  return extensions.contains(QFileInfo{QString::fromStdString(path)}.suffix().toLower());
}

bool hasTab(const anisthesia::Result& result, const std::string& pageTitle) {
  if (pageTitle.empty()) return false;

  return std::ranges::any_of(result.media, [&pageTitle](const anisthesia::Media& media) {
    return std::ranges::any_of(media.information, [&pageTitle](const auto& information) {
      if (information.type != anisthesia::MediaInfoType::Tab) return false;
      if (!information.value.starts_with(pageTitle)) return false;
      // Chrome adds the state of the tab (e.g. ` - Audio playing`), in the language of the user
      const auto rest = std::string_view{information.value}.substr(pageTitle.size());
      return rest.empty() || rest.starts_with(" - ");
    });
  });
}

std::vector<Candidate> orderCandidates(const std::vector<anisthesia::Result>& results,
                                       const anisthesia::PlayerId& currentPlayerId,
                                       const std::optional<anisthesia::Media>& currentMedia) {
  std::vector<Candidate> candidates;

  for (const auto& result : results) {
    const bool music = isPlayingMusic(result);
    for (auto& media : splitMedia(result)) {
      // The title is the name of the song, which may be that of an anime as well
      if (music && !hasUrl(media)) continue;
      candidates.push_back({&result, std::move(media)});
    }
  }

  // A paused session comes last, so that a tab left open does not hide an episode playing
  // elsewhere. Otherwise the session followed so far comes first, so that another one does not
  // take over while it is still playing.
  std::ranges::stable_sort(candidates, {}, [&](const Candidate& candidate) {
    const bool samePlayer = candidate.result->id == currentPlayerId;
    const bool sameMedia =
        samePlayer && currentMedia && isSameMedia(candidate.media, *currentMedia);
    return std::tuple{isPaused(candidate.media), !samePlayer, !sameMedia};
  });

  return candidates;
}

}  // namespace track::media
