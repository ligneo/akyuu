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

#include "discord.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUuid>
#include <chrono>

#include "akyuu/accounts.hpp"
#include "akyuu/settings.hpp"
#include "base/log.hpp"
#include "sync/service.hpp"

namespace share {

using namespace Qt::StringLiterals;

namespace {

enum Opcode {
  Handshake = 0,
  Frame = 1,
};

// Discord listens on one of ten sockets, in the runtime directory or one of the sandbox folders
// a Flatpak or Snap install uses.
QStringList socketPaths() {
  QStringList paths;

#ifdef Q_OS_WIN
  // On Windows they are named pipes, \\.\pipe\discord-ipc-N. QLocalSocket adds that prefix
  // to a bare name, so a full path here would point at a pipe that never exists.
  for (int i = 0; i < 10; ++i) paths.append(u"discord-ipc-%1"_s.arg(i));
#else
  auto runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);

  if (runtime.isEmpty()) runtime = QDir::tempPath();

  const QStringList directories{
      runtime,
      u"%1/app/com.discordapp.Discord"_s.arg(runtime),
      u"%1/snap.discord"_s.arg(runtime),
      // The Vesktop Flatpak keeps its arRPC socket in the sandbox's own runtime directory,
      // which Flatpak shows to the host here.
      u"%1/.flatpak/dev.vencord.Vesktop/xdg-run"_s.arg(runtime),
  };

  for (const auto& directory : directories) {
    for (int i = 0; i < 10; ++i) {
      paths.append(u"%1/discord-ipc-%2"_s.arg(directory).arg(i));
    }
  }
#endif

  return paths;
}

}  // namespace

Discord::Discord(QObject* parent) : QObject(parent) {
  // Discord may start after the episode, or restart during it. The activity is sent then, rather
  // than with the next episode.
  constexpr auto kRetryInterval = std::chrono::seconds{15};
  retryTimer_.setInterval(kRetryInterval);
  connect(&retryTimer_, &QTimer::timeout, this, &Discord::retry);
  connect(&socket_, &QLocalSocket::disconnected, this, [this]() {
    if (pending_) retryTimer_.start();
  });
}

void Discord::retry() {
  if (!pending_ || !akyuu::settings.discordEnabled()) {
    pending_.reset();
    retryTimer_.stop();
    return;
  }
  if (!connectToDiscord()) return;

  send(Opcode::Frame, *pending_);
  retryTimer_.stop();
}

bool Discord::connectToDiscord() {
  if (socket_.state() == QLocalSocket::ConnectedState) return true;

  for (const auto& path : socketPaths()) {
    socket_.connectToServer(path);
    if (socket_.waitForConnected(200)) {
      send(Opcode::Handshake,
           {{u"v"_s, 1},
            {u"client_id"_s, QString::fromStdString(akyuu::settings.discordApplicationId())}});
      // Discord drops commands that arrive before it answers the handshake, so the first
      // activity after connecting never showed up. Wait for its READY event first.
      if (waitForReady()) {
        qDebug() << "Connected to Discord:" << path;
        return true;
      }
      qDebug() << "Discord did not answer the handshake:" << path;
    }
    socket_.abort();
  }

  return false;
}

bool Discord::waitForReady() {
  constexpr qint64 kTimeout = 5000;
  QElapsedTimer timer;
  timer.start();

  const auto waitFor = [&](const qint64 bytes) {
    while (socket_.bytesAvailable() < bytes) {
      const auto remaining = kTimeout - timer.elapsed();
      if (remaining <= 0 || !socket_.waitForReadyRead(static_cast<int>(remaining))) return false;
    }
    return true;
  };

  while (waitFor(8)) {
    const auto header = socket_.read(8);
    const auto opcode = qFromLittleEndian<quint32>(header.constData());
    const auto length = qFromLittleEndian<quint32>(header.constData() + 4);
    if (!waitFor(length)) return false;

    const auto message = QJsonDocument::fromJson(socket_.read(length)).object();
    // Anything but a frame is Discord closing the connection with an error
    if (opcode != Opcode::Frame) return false;
    if (message[u"evt"_s].toString() == u"READY"_s) return true;
  }

  return false;
}

// Every frame is a little-endian opcode and length, then the JSON.
void Discord::send(const int opcode, const QJsonObject& payload) {
  const auto json = QJsonDocument{payload}.toJson(QJsonDocument::Compact);

  QByteArray frame;
  frame.resize(8);

  qToLittleEndian<quint32>(opcode, frame.data());
  qToLittleEndian<quint32>(json.size(), frame.data() + 4);
  frame.append(json);

  socket_.write(frame);
  socket_.flush();
}

void Discord::applySettings() {
  if (!akyuu::settings.discordEnabled()) clearPresence();
  emit settingsApplied();
}

void Discord::updatePresence(QString details, QString state, const QString& largeImage,
                             const std::time_t timestamp, const bool force) {
  if (!force && !akyuu::settings.discordEnabled()) return;

  // Discord turns down an activity with longer lines
  constexpr qsizetype kLimit = 64;
  for (auto text : {&details, &state}) {
    if (text->size() > kLimit) *text = text->left(kLimit - 3) + u"..."_s;
  }

  const auto service = services::currentServiceId();

  const auto userName = [service]() -> QString {
    switch (service) {
      case services::ServiceId::AniList:
        return QString::fromStdString(akyuu::accounts.anilistUsername());
      case services::ServiceId::Kitsu:
        return QString::fromStdString(akyuu::accounts.kitsuUsername());
      case services::ServiceId::MyAnimeList:
        return QString::fromStdString(akyuu::accounts.myanimelistUsername());
      default:
        return {};
    }
  }();

  const auto smallText = akyuu::settings.discordUsernameEnabled() && !userName.isEmpty()
                             ? u"%1 at %2"_s.arg(userName).arg(services::serviceName(service))
                             : services::serviceName(service);

  QJsonObject assets;
  assets[u"large_image"_s] = largeImage.isEmpty() ? u"default"_s : largeImage;
  assets[u"large_text"_s] = details;
  assets[u"small_image"_s] = services::serviceSlug(service);
  assets[u"small_text"_s] = smallText;

  // Type 3 is Watching. `name` heads the activity card in place of the application name, and
  // status display type 2 puts `details` under the user's name in the member list.
  QJsonObject activity;
  activity[u"name"_s] = details;
  activity[u"type"_s] = 3;
  activity[u"status_display_type"_s] = 2;
  activity[u"details"_s] = details;
  activity[u"state"_s] = state;
  activity[u"assets"_s] = assets;

  if (akyuu::settings.discordTimeEnabled()) {
    activity[u"timestamps"_s] = QJsonObject{{u"start"_s, static_cast<qint64>(timestamp)}};
  }

  pending_ = QJsonObject{
      {u"cmd"_s, u"SET_ACTIVITY"_s},
      {u"nonce"_s, QUuid::createUuid().toString(QUuid::WithoutBraces)},
      {u"args"_s,
       QJsonObject{
           {u"pid"_s, QCoreApplication::applicationPid()},
           {u"activity"_s, activity},
       }},
  };

  if (!connectToDiscord()) {
    retryTimer_.start();
    return;
  }

  send(Opcode::Frame, *pending_);
  retryTimer_.stop();
}

void Discord::clearPresence() {
  pending_.reset();
  retryTimer_.stop();

  if (socket_.state() != QLocalSocket::ConnectedState) return;

  send(Opcode::Frame, {
                          {u"cmd"_s, u"SET_ACTIVITY"_s},
                          {u"nonce"_s, QUuid::createUuid().toString(QUuid::WithoutBraces)},
                          {u"args"_s, QJsonObject{{u"pid"_s, QCoreApplication::applicationPid()}}},
                      });
}

}  // namespace share
