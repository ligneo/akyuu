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

#include "anime_list_view_base.hpp"

#include <QDesktopServices>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListView>
#include <QTreeView>
#include <QUrl>
#include <memory>
#include <utility>

#include "akyuu/settings.hpp"
#include "gui/common/episode_buttons.hpp"
#include "gui/main/main_window.hpp"
#include "gui/main/navigation_item_delegate.hpp"
#include "gui/main/navigation_widget.hpp"
#include "gui/main/now_playing_widget.hpp"
#include "gui/main/status_bar_controller.hpp"
#include "gui/media/media_dialog.hpp"
#include "gui/media/media_menu.hpp"
#include "gui/models/anime_list_model.hpp"
#include "gui/models/anime_list_proxy_model.hpp"
#include "gui/utils/format.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_utils.hpp"
#include "media/anime_utils.hpp"
#include "sync/service.hpp"
#include "track/play.hpp"

namespace gui {

// Owned by the view rather than by the page: a page that switches between the list and the cards
// deletes the old view, and a helper left behind would still answer the shared search box with a
// pointer to it (the crash in `filterByText`).
ListViewBase::ListViewBase(QAbstractItemView* view, AnimeListModel* model,
                           AnimeListProxyModel* proxyModel, AnimeListContext context)
    : QObject(view), m_view(view), m_model(model), m_proxyModel(proxyModel), m_context(context) {
  m_view->setContextMenuPolicy(Qt::CustomContextMenu);
  m_view->setSelectionMode(QAbstractItemView::SelectionMode::ExtendedSelection);

  m_proxyModel->setSourceModel(m_model);
  m_view->setModel(m_proxyModel);

  connect(mainWindow()->searchBox(), &QLineEdit::textChanged, this, &ListViewBase::filterByText);

  connect(m_view, &QAbstractItemView::doubleClicked, this, [this](const QModelIndex& index) {
    triggerClickAction(index, akyuu::settings.listDoubleClickAction());
  });

  connect(m_view, &QWidget::customContextMenuRequested, this, &ListViewBase::showMediaMenu);

  connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this,
          &ListViewBase::updateSelectionStatus);
}

EpisodeButtons* ListViewBase::createEpisodeButtons(
    std::function<QRect(const QModelIndex&)> barRect) {
  if (m_context != AnimeListContext::List) return nullptr;

  const auto buttons = new EpisodeButtons(m_view, std::move(barRect));
  connect(buttons, &EpisodeButtons::clicked, this, &ListViewBase::changeEpisode);
  return buttons;
}

void ListViewBase::filterByText(const QString& text) {
  // The search box is shared, and each page keeps its own text for it.
  if (!m_view->isVisible()) return;
  m_proxyModel->setTextFilter(text);
}

void ListViewBase::openAnimePage(const QModelIndex& index) {
  const auto mappedIndex = m_proxyModel->mapToSource(index);
  const auto anime = m_model->getAnime(mappedIndex);
  if (!anime) return;
  QDesktopServices::openUrl(QUrl{services::animePageUrl(anime->id)});
}

void ListViewBase::playNextEpisode(const QModelIndex& index) {
  const auto mappedIndex = m_proxyModel->mapToSource(index);
  const auto item = m_model->getAnime(mappedIndex);
  if (!item) return;

  const auto number = track::nextEpisodeNumber(item->id);

  if (!number) {
    mainWindow()->statusBarController()->clearMessage(StatusBarController::Source::Playback);
    return;
  }

  if (track::playEpisode(item->id, *number)) {
    mainWindow()->statusBarController()->clearMessage(StatusBarController::Source::Playback);
    return;
  }

  mainWindow()->statusBarController()->showMessage({
      .source = StatusBarController::Source::Playback,
      .text = tr("Could not find episode #%1 (%2).").arg(*number).arg(anime::preferredTitle(*item)),
      .spin = false,
  });
}

void ListViewBase::showMediaDialog(const QModelIndex& index) {
  const auto mappedIndex = m_proxyModel->mapToSource(index);
  const auto anime = m_model->getAnime(mappedIndex);
  if (!anime) return;
  MediaDialog::show(mainWindow(), MediaDialogPage::Details, *anime);
}

MediaMenu* ListViewBase::createMediaMenu() {
  const auto indexes = selectedIndexes();
  if (indexes.isEmpty()) return nullptr;

  QList<Anime> items;
  QMap<int, ListEntry> entries;

  for (auto selectedIndex : indexes) {
    const auto index = m_proxyModel->mapToSource(selectedIndex);
    if (const auto item = m_model->getAnime(index)) {
      items.push_back(*item);
      if (const auto entry = m_model->getListEntry(index)) {
        entries[item->id] = *entry;
      }
    }
  }

  return new MediaMenu(m_view, items, entries, m_view->selectionModel(), m_context);
}

void ListViewBase::showMediaMenu() {
  if (const auto menu = createMediaMenu()) menu->popup();
}

// v1's keys on the anime list. Each one does what the matching menu entry does, confirmation
// included, so the keyboard cannot reach anything the menu would not.
bool ListViewBase::handleKeyPress(const QKeyEvent* event) {
  const auto current = m_view->currentIndex();
  const auto key = event->key();
  const bool control = event->modifiers() & Qt::ControlModifier;
  // Ctrl and Shift with +, - and 0 zoom the page, so they must not edit the list
  const bool shift = event->modifiers() & Qt::ShiftModifier;

  // Enter acts like a double click
  if ((key == Qt::Key_Return || key == Qt::Key_Enter) && !control) {
    if (current.isValid()) triggerClickAction(current, akyuu::settings.listDoubleClickAction());
    return true;
  }

  const auto withMenu = [this](auto&& action) {
    const std::unique_ptr<MediaMenu> menu{createMediaMenu()};
    if (menu) action(*menu);
    return true;
  };

  if (key == Qt::Key_Delete && !control && m_context == AnimeListContext::List) {
    return withMenu([](const MediaMenu& menu) { menu.removeFromList(); });
  }

  if (!control) return false;

  if (shift) {
    switch (key) {
      case Qt::Key_Plus:
      case Qt::Key_Equal:
      case Qt::Key_Minus:
      case Qt::Key_Underscore:
        return false;
    }
    if (key >= Qt::Key_0 && key <= Qt::Key_9) return false;
  }

  switch (key) {
    case Qt::Key_C:
      return withMenu([](const MediaMenu& menu) { menu.copyTitles(); });
    case Qt::Key_O:
      return withMenu([](const MediaMenu& menu) { menu.openFolder(); });
    case Qt::Key_Plus:
    case Qt::Key_Equal:
      changeEpisode(current, 1);
      return true;
    case Qt::Key_Minus:
      changeEpisode(current, -1);
      return true;
  }

  if (key >= Qt::Key_0 && key <= Qt::Key_9 && m_context == AnimeListContext::List) {
    const int score = (key - Qt::Key_0) * 10;
    return withMenu([score](const MediaMenu& menu) { menu.editScore(score); });
  }

  return false;
}

bool ListViewBase::keepsShortcut(const QKeyEvent* event) const {
  if (m_context != AnimeListContext::List) return false;

  // The keys on the numeric keypad come with a modifier of their own
  const auto modifiers = event->modifiers() & ~Qt::KeypadModifier;
  return modifiers == Qt::ControlModifier && event->key() == Qt::Key_Plus;
}

// v1's `IncrementEpisode` and `DecrementEpisode`, for the item that has the focus
void ListViewBase::changeEpisode(const QModelIndex& index, const int step) {
  if (!index.isValid() || m_context != AnimeListContext::List) return;

  const auto sourceIndex = m_proxyModel->mapToSource(index);
  const auto item = m_model->getAnime(sourceIndex);
  const auto entry = m_model->getListEntry(sourceIndex);
  if (!item || !anime::list::isInList(entry)) return;

  const int number = entry->watched_episodes + step;
  if (number < 0 || (item->episode_count > 0 && number > item->episode_count)) return;

  if (step > 0) {
    anime::list::save(anime::list::entryWithEpisodeWatched(*item, entry, number));
  } else {
    auto updated = *entry;
    updated.watched_episodes = number;
    anime::list::save(updated);
  }
}

void ListViewBase::updateSelectionStatus(const QItemSelection&, const QItemSelection&) {
  const auto n_selected = selectedIndexes().size();

  if (!n_selected) {
    mainWindow()->statusBarController()->clearMessage(StatusBarController::Source::Selection);
    return;
  }

  int n_episodes = 0;
  int n_score = 0;
  double total_score = 0.0;
  double average_score = 0.0;

  for (const auto index : selectedIndexes()) {
    const auto anime = m_model->getAnime(m_proxyModel->mapToSource(index));
    if (!anime) continue;
    if (anime->episode_count > 0) n_episodes += anime->episode_count;
    if (anime->score) {
      ++n_score;
      total_score += anime->score;
    }
  }

  if (n_score) average_score = total_score / n_score;

  const QStringList parts{
      tr("%n item(s) selected", nullptr, n_selected),
      tr("%n episode(s)", nullptr, n_episodes),
      tr("%1 average").arg(formatScore(average_score)),
  };

  mainWindow()->statusBarController()->showMessage({
      .source = StatusBarController::Source::Selection,
      .text = parts.join(" · "),
      .spin = false,
  });
}

QModelIndexList ListViewBase::selectedIndexes() {
  const auto model = m_view->selectionModel();
  return model->selectedRows().size() ? model->selectedRows() : model->selectedIndexes();
}

// v1 lets the user choose what a click does. Its "edit details" and "view anime info" both open
// the same dialog here, so they are one entry.
void ListViewBase::triggerClickAction(const QModelIndex& index, const std::string& action) {
  if (action == "details") {
    showMediaDialog(index);
  } else if (action == "animePage") {
    openAnimePage(index);
  } else if (action == "playNextEpisode") {
    playNextEpisode(index);
  } else if (action == "openFolder") {
    const auto sourceIndex = m_proxyModel->mapToSource(index);
    const auto item = m_model->getAnime(sourceIndex);
    if (!item) return;
    QMap<int, ListEntry> entries;
    if (const auto entry = m_model->getListEntry(sourceIndex)) entries[item->id] = *entry;
    MediaMenu{m_view, {*item}, entries, m_view->selectionModel(), m_context}.openFolder();
  }
}

}  // namespace gui
