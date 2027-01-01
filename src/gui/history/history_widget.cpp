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

#include "history_widget.hpp"

#include <QDesktopServices>
#include <QHeaderView>
#include <QLayout>
#include <QMenu>
#include <QShortcut>
#include <QToolButton>
#include <QUrl>

#include "akyuu/settings.hpp"
#include "gui/common/header_view.hpp"
#include "gui/main/main_window.hpp"
#include "gui/media/media_dialog.hpp"
#include "gui/models/history_model.hpp"
#include "gui/models/history_proxy_model.hpp"
#include "gui/utils/theme.hpp"
#include "gui/utils/widgets.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_utils.hpp"
#include "sync/queue.hpp"
#include "sync/service.hpp"

namespace gui {

HistoryWidget::HistoryWidget(QWidget* parent)
    : PageWidget{parent},
      m_model(new HistoryModel(parent)),
      m_proxyModel(new HistoryProxyModel(parent)),
      m_view(new QTreeView(parent)) {
  m_proxyModel->setSourceModel(m_model);
  m_proxyModel->sort(HistoryModel::COLUMN_MODIFIED, Qt::SortOrder::DescendingOrder);

  m_view->setObjectName("historyView");
  HeaderView::install(m_view);
  m_view->setFrameShape(QFrame::Shape::NoFrame);
  m_view->setModel(m_proxyModel);
  m_view->setAlternatingRowColors(true);
  m_view->setAllColumnsShowFocus(true);
  m_view->setContextMenuPolicy(Qt::CustomContextMenu);
  m_view->setRootIsDecorated(false);
  m_view->setUniformRowHeights(true);

  m_view->header()->setSectionsMovable(false);
  m_view->header()->setStretchLastSection(false);
  m_view->header()->setTextElideMode(Qt::ElideRight);
  m_view->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
  m_view->header()->setSectionResizeMode(HistoryModel::COLUMN_TITLE, QHeaderView::Stretch);
  m_view->header()->setSectionResizeMode(HistoryModel::COLUMN_DETAILS, QHeaderView::Stretch);

  layout()->addWidget(m_view);

  initToolbar();

  connect(m_view, &QWidget::customContextMenuRequested, this, &HistoryWidget::showContextMenu);
  connect(m_view, &QTreeView::doubleClicked, this, &HistoryWidget::showMediaDialog);

  // Enter acts like a double click, as in v1. `activated` would also follow a single click in styles
  // that ask for it.
  for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) {
    connect(new QShortcut(key, m_view, nullptr, nullptr, Qt::WidgetShortcut), &QShortcut::activated,
            this, [this]() { showMediaDialog(m_view->currentIndex()); });
  }
}

void HistoryWidget::initToolbar() {
  const auto actionMore = new QAction(theme.getIcon("more_horiz"), tr("More"), this);
  m_toolbar->addAction(actionMore);

  auto* menu = new QMenu(this);
  menu->addAction(tr("Clear history..."), this, &HistoryWidget::clearHistory);
  menu->addAction(tr("Clear queue..."), this, &HistoryWidget::clearQueue);

  const auto moreButton = static_cast<QToolButton*>(m_toolbar->widgetForAction(actionMore));
  moreButton->setPopupMode(QToolButton::InstantPopup);
  moreButton->setMenu(menu);
}

void HistoryWidget::showContextMenu() const {
  const auto index = m_view->currentIndex();

  if (!index.isValid()) return;

  auto* menu = new QMenu(m_view);
  menu->setAttribute(Qt::WA_DeleteOnClose);

  menu->addAction(theme.getIcon("info"), tr("Details"), this,
                  [this, index]() { showMediaDialog(index); });
  menu->addAction(theme.getIcon("delete"), tr("Remove..."), this,
                  [this, index]() { removeItem(index); });

  menu->popup(QCursor::pos());
}

void HistoryWidget::showMediaDialog(const QModelIndex& index) const {
  const auto historyItem = getHistoryItem(index);
  if (!historyItem) return;

  const auto item = anime::db.item(historyItem->anime_id);
  if (!item) return;

  MediaDialog::show(mainWindow(), MediaDialogPage::Details, *item);
}

void HistoryWidget::removeItem(const QModelIndex& index) const {
  const auto historyItem = getHistoryItem(index);
  if (!historyItem) return;

  const auto item = anime::db.item(historyItem->anime_id);
  const auto title = item ? QString::fromStdString(anime::preferredTitle(*item)) : tr("Unknown");

  if (confirm(nullptr, tr("Do you want to remove this entry from history?"),
              tr("%1 - Episode %2").arg(title, QString::number(historyItem->episode)),
              tr("Remove"))) {
    anime::history.remove(historyItem->id);
  }
}

void HistoryWidget::clearHistory() const {
  if (confirm(nullptr, tr("Do you want to clear your history?"),
              tr("All entries will be permanently removed."), tr("Clear"))) {
    anime::history.clear();
  }
}

void HistoryWidget::clearQueue() const {
  const auto informativeText = tr("Any changes not yet synchronized with %1 will be discarded.")
                                   .arg(services::serviceName(services::currentServiceId()));

  if (confirm(nullptr, tr("Do you want to clear the sync queue?"), informativeText, tr("Clear"))) {
    services::queue.clear();
  }
}

const anime::HistoryItem* HistoryWidget::getHistoryItem(const QModelIndex& index) const {
  const int role = static_cast<int>(HistoryItemDataRole::HistoryItem);
  return index.data(role).value<const anime::HistoryItem*>();
}

}  // namespace gui
