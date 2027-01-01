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
  Ping = 3,
  Pong = 4,
};

// Discord turns down a whole activity for a text of one character, such as the title "K"
bool isShown(const QString& text) {
  return text.trimmed().size() >= 2;
}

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

  // A Discord that takes the connection but never answers is given up on, without the window
  // waiting for it
  constexpr auto kHandshakeTimeout = std::chrono::seconds{5};
  handshakeTimer_.setSingleShot(true);
  handshakeTimer_.setInterval(kHandshakeTimeout);
  connect(&handshakeTimer_, &QTimer::timeout, this, [this]() {
    qDebug() << "Discord did not answer the handshake:" << socket_.serverName();
    ++pathIndex_;  // another socket next time, in case another client is listening there
    socket_.abort();
  });

  connect(&socket_, &QLocalSocket::readyRead, this, &Discord::readFrames);
  connect(&socket_, &QLocalSocket::disconnected, this, [this]() {
    ready_ = false;
    handshakeTimer_.stop();
    if (pending_) retryTimer_.start();
  });
}

void Discord::retry() {
  if (!pending_ || !akyuu::settings.discordEnabled()) {
    pending_.reset();
    retryTimer_.stop();
    return;
  }
  sendPending();
}

// Sends the activity once Discord is ready. Until then it connects, and the activity goes out when
// Discord answers.
void Discord::sendPending() {
  if (!pending_) return;

  if (ready_) {
    send(Opcode::Frame, *pending_);
    retryTimer_.stop();
    return;
  }

  if (socket_.state() != QLocalSocket::UnconnectedState) return;  // waiting for the answer

  if (!connectToDiscord()) retryTimer_.start();
}

bool Discord::connectToDiscord() {
  const auto paths = socketPaths();

  for (qsizetype i = 0; i < paths.size(); ++i) {
    const auto& path = paths[(pathIndex_ + i) % paths.size()];
    socket_.connectToServer(path);
    if (socket_.waitForConnected(200)) {
      pathIndex_ = (pathIndex_ + i) % paths.size();
      // Discord drops commands that arrive before it answers the handshake, so the first
      // activity after connecting never showed up. It is sent when the READY event comes.
      send(Opcode::Handshake,
           {{u"v"_s, 1},
            {u"client_id"_s, QString::fromStdString(akyuu::settings.discordApplicationId())}});
      handshakeTimer_.start();
      return true;
    }
    socket_.abort();
  }

  return false;
}

void Discord::readFrames() {
  while (socket_.bytesAvailable() >= 8) {
    const auto header = socket_.peek(8);
    const auto opcode = qFromLittleEndian<quint32>(header.constData());
    const auto length = qFromLittleEndian<quint32>(header.constData() + 4);
    // Waiting for a length that makes no sense would leave the connection open and silent
    constexpr quint32 kMaxLength = 1024 * 1024;
    if (length > kMaxLength) {
      qWarning() << "Discord sent an invalid frame";
      socket_.abort();
      return;
    }
    if (socket_.bytesAvailable() < 8 + static_cast<qint64>(length)) return;

    socket_.skip(8);
    const auto message = QJsonDocument::fromJson(socket_.read(length)).object();

    if (opcode == Opcode::Ping) {
      send(Opcode::Pong, message);
      continue;
    }

    // Anything else but a frame is Discord closing the connection with an error
    if (opcode != Opcode::Frame) {
      socket_.abort();
      return;
    }

    const auto event = message[u"evt"_s].toString();
    if (event == u"ERROR"_s) {
      // Such as for an activity it does not accept, which would otherwise just not show up
      const auto data = message[u"data"_s].toObject();
      qWarning() << "Discord:" << data[u"code"_s].toInt() << data[u"message"_s].toString();
    }

    if (!ready_ && event == u"READY"_s) {
      qDebug() << "Connected to Discord:" << socket_.serverName();
      ready_ = true;
      handshakeTimer_.stop();
      sendPending();
    }
  }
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
  assets[u"large_image"_s] = largeImage.startsWith(u"https://") ? largeImage : u"default"_s;
  if (isShown(details)) assets[u"large_text"_s] = details;
  assets[u"small_image"_s] = services::serviceSlug(service);
  if (isShown(smallText)) assets[u"small_text"_s] = smallText;

  // Type 3 is Watching. `name` heads the activity card in place of the application name, and
  // status display type 2 puts `details` under the user's name in the member list.
  QJsonObject activity;
  activity[u"type"_s] = 3;
  if (isShown(details)) {
    activity[u"name"_s] = details;
    activity[u"status_display_type"_s] = 2;
    activity[u"details"_s] = details;
  }
  // A special or a film has no episode number to show
  if (isShown(state)) activity[u"state"_s] = state;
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

  sendPending();
}

void Discord::clearPresence() {
  pending_.reset();
  retryTimer_.stop();

  if (!ready_) return;

  send(Opcode::Frame, {
                          {u"cmd"_s, u"SET_ACTIVITY"_s},
                          {u"nonce"_s, QUuid::createUuid().toString(QUuid::WithoutBraces)},
                          {u"args"_s, QJsonObject{{u"pid"_s, QCoreApplication::applicationPid()}}},
                      });
}

}  // namespace share
