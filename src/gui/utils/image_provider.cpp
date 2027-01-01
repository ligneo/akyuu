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

#include "image_provider.hpp"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QImage>
#include <QImageReader>
#include <QNetworkRequest>
#include <QPixmapCache>
#include <QRestReply>
#include <QTimer>
#include <QUrl>
#include <QtConcurrentRun>

#include "akyuu/network.hpp"
#include "akyuu/path.hpp"
#include "base/string.hpp"
#include "media/anime_db.hpp"
#include "media/anime_utils.hpp"
#include "sync/service.hpp"

namespace gui {

namespace {

constexpr int kPixmapCacheLimitKb = 200 * 1024;  // 200MB
constexpr int kRetryCooldownSecs = 60;

QString cacheKey(const int id) {
  return u"poster/%1"_s.arg(id);
}

}  // namespace

ImageProvider::ImageProvider() : QObject() {
  QPixmapCache::setCacheLimit(kPixmapCacheLimitKb);
}

void ImageProvider::init() {
  m_manager = new QRestAccessManager(akyuu::network(), this);
}

void ImageProvider::fetchPoster(const int id, const bool revalidate) {
  const auto item = anime::db.item(id);

  if (!item || item->image_url.empty()) return;

  QNetworkRequest request{QString::fromStdString(item->image_url)};

  if (revalidate) {
    if (const QFileInfo file{fileName(id)}; file.exists()) {
      request.setHeader(QNetworkRequest::IfModifiedSinceHeader, file.lastModified());
    }
  }

  m_manager->get(request, this, [this, id](QRestReply& reply) {
    // The poster on disk is still current. Its date is renewed, or it would be asked again every
    // time it is shown, since being stale is judged by that date.
    if (reply.httpStatus() == 304) {
      QFile file{fileName(id)};
      if (file.open(QIODevice::ReadWrite)) {
        file.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);
      }
      return;
    }

    if (!reply.isHttpStatusSuccess() || reply.hasError()) {
      if (reply.httpStatus() == 404) {
        if (const auto item = anime::db.item(id)) {
          auto updatedItem = *item;
          updatedItem.image_url.clear();
          anime::db.updateItem(updatedItem);
        }
        return;
      }
      // Nothing asks for the poster again on its own, so a network error would leave it empty.
      QTimer::singleShot(std::chrono::seconds{kRetryCooldownSecs}, this,
                         [this, id]() { emit posterChanged(id); });
      return;
    }

    // A page that is not an image (e.g. an error page sent with a success status) would replace a
    // good poster and be read as no poster at all
    auto body = reply.readBody();
    QBuffer buffer{&body};
    if (!QImageReader{&buffer}.canRead()) {
      qWarning() << "Poster is not an image:" << id;
      return;
    }

    QFile file{fileName(id)};
    QDir().mkpath(QFileInfo(file).path());
    if (!file.open(QIODevice::WriteOnly)) return;
    file.write(body);
    file.close();
    m_retryAfter.remove(id);
    reloadPoster(id);
  });
}

QPixmap ImageProvider::loadPoster(const int id) {
  if (QPixmap pixmap; QPixmapCache::find(cacheKey(id), &pixmap)) {
    return pixmap;
  }

  if (m_loading.contains(id) || !canRetry(id)) {
    return QPixmap{};
  }

  m_loading.insert(id);

  const auto future = QtConcurrent::run([fileName = fileName(id)] {
    QImageReader reader(fileName);
    return reader.read();
  });

  const auto watcher = new QFutureWatcher<QImage>(this);
  connect(watcher, &QFutureWatcherBase::finished, this, [this, id, watcher]() {
    watcher->deleteLater();
    m_loading.remove(id);

    const QImage image = watcher->result();

    if (image.isNull()) {
      retryAfter(id);
      fetchPoster(id);
    } else {
      QPixmapCache::insert(cacheKey(id), QPixmap::fromImage(image));
      if (isStale(id)) fetchPoster(id, true);
    }

    emit posterChanged(id);
  });
  watcher->setFuture(future);

  return QPixmap{};
}

void ImageProvider::reloadPoster(const int id) {
  QPixmapCache::remove(cacheKey(id));
  loadPoster(id);
}

QPixmap ImageProvider::loadUserImage(const QString& url) {
  if (url.isEmpty()) return {};

  const auto key = u"user/%1"_s.arg(url);
  QPixmap pixmap;
  if (QPixmapCache::find(key, &pixmap)) return pixmap;

  const QFileInfo file{userImageFileName(url)};
  if (file.exists() && pixmap.load(file.filePath())) {
    QPixmapCache::insert(key, pixmap);
    // The address of an avatar stays the same when it is replaced, so the file is checked with the
    // date it was saved, which costs an empty reply while nothing changed
    constexpr int kStaleDays = 1;
    if (!m_userImagesChecked.contains(url) &&
        file.lastModified().daysTo(QDateTime::currentDateTime()) >= kStaleDays) {
      fetchUserImage(url, true);
    }
    return pixmap;
  }

  fetchUserImage(url, false);
  return {};
}

void ImageProvider::fetchUserImage(const QString& url, const bool revalidate) {
  // Once a session, so that a failed request is not repeated on every repaint
  if (m_userImagesChecked.contains(url)) return;
  m_userImagesChecked.insert(url);

  QNetworkRequest request{QUrl{url}};
  const auto fileName = userImageFileName(url);
  if (revalidate) {
    request.setHeader(QNetworkRequest::IfModifiedSinceHeader, QFileInfo(fileName).lastModified());
  }

  m_manager->get(request, this, [this, url, fileName](QRestReply& reply) {
    if (reply.httpStatus() == 304) {
      // Still current, which is not asked again for another day
      QFile file{fileName};
      if (file.open(QIODevice::ReadWrite)) {
        file.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);
      }
      return;
    }
    if (!reply.isHttpStatusSuccess() || reply.hasError()) return;

    QFile file{fileName};
    QDir().mkpath(QFileInfo(file).path());
    if (!file.open(QIODevice::WriteOnly)) return;
    file.write(reply.readBody());
    file.close();
    QPixmapCache::remove(u"user/%1"_s.arg(url));
    emit userImageChanged(url);
  });
}

// Named after the address, which differs between the services and the avatar and the banner
QString ImageProvider::userImageFileName(const QString& url) const {
  const auto hash = QCryptographicHash::hash(url.toUtf8(), QCryptographicHash::Sha1).toHex();
  auto extension = QFileInfo(QUrl{url}.path()).suffix();
  if (extension.isEmpty()) extension = u"jpg"_s;
  const auto path = QString::fromStdString(akyuu::get_data_path());
  return u"%1/cache/user/%2.%3"_s.arg(path, QString::fromLatin1(hash), extension);
}

QString ImageProvider::cachePath() const {
  const auto path = QString::fromStdString(akyuu::get_data_path());
  const auto service = services::serviceSlug(services::currentServiceId());
  return u"%1/cache/%2/media"_s.arg(path, service);
}

void ImageProvider::clearCache() {
  QDir(cachePath()).removeRecursively();
  QPixmapCache::clear();
}

QString ImageProvider::fileName(const int id) const {
  auto extension = u"jpg"_s;
  if (const auto item = anime::db.item(id); item && !item->image_url.empty()) {
    const QUrl url{QString::fromStdString(item->image_url)};
    if (const auto suffix = QFileInfo(url.path()).suffix(); !suffix.isEmpty()) {
      extension = suffix;
    }
  }

  return u"%1/%2.%3"_s.arg(cachePath(), QString::number(id), extension);
}

bool ImageProvider::isStale(const int id) const {
  constexpr int kStaleDays = 7;

  const auto item = anime::db.item(id);

  if (!item) return false;

  if (anime::airingStatus(*item) == anime::Status::FinishedAiring) {
    return false;
  }

  const QFileInfo file{fileName(id)};
  return file.lastModified().daysTo(QDateTime::currentDateTime()) >= kStaleDays;
}

bool ImageProvider::canRetry(const int id) const {
  const auto it = m_retryAfter.find(id);
  return it == m_retryAfter.end() || QDateTime::currentDateTime() >= it.value();
}

void ImageProvider::retryAfter(const int id) {
  m_retryAfter[id] = QDateTime::currentDateTime().addSecs(kRetryCooldownSecs);
}

}  // namespace gui
