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

#include "anime_list_view_cards.hpp"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QWheelEvent>

#include "gui/common/anime_list_item_delegate_cards.hpp"
#include "gui/common/anime_list_view_base.hpp"
#include "gui/models/anime_list_model.hpp"
#include "gui/models/anime_list_proxy_model.hpp"
#include "gui/utils/content_filter.hpp"
#include "gui/utils/painters.hpp"

namespace gui {

ListViewCards::ListViewCards(QWidget* parent, AnimeListModel* model,
                             AnimeListProxyModel* proxyModel, AnimeListContext context)
    : QListView(parent), m_base(new ListViewBase(this, model, proxyModel, context)) {
  setFrameShape(QFrame::Shape::NoFrame);

  const auto delegate = new ListItemDelegateCards(this);
  delegate->setContentFilter(context == AnimeListContext::Search);
  delegate->setEpisodeButtons(m_base->createEpisodeButtons([this](const QModelIndex& index) {
    return ListItemDelegateCards::progressBarRect(visualRect(index), this);
  }));
  setItemDelegate(delegate);

  connect(&contentFilter(), &ContentFilter::changed, viewport(), qOverload<>(&QWidget::update));
  connect(&contentFilter(), &ContentFilter::revealed, viewport(), qOverload<>(&QWidget::update));

  setViewMode(QListView::ViewMode::IconMode);
  setResizeMode(QListView::ResizeMode::Adjust);
  setSpacing(16);
  setUniformItemSizes(true);
  setWordWrap(true);
}

bool ListViewCards::event(QEvent* event) {
  if (event->type() == QEvent::ShortcutOverride &&
      m_base->keepsShortcut(static_cast<QKeyEvent*>(event))) {
    event->accept();
    return true;
  }
  return QListView::event(event);
}

// The title tooltip carries what the narrow list columns cut off, and a card shows all of it
// already. Its poster also made it big enough to open over the cursor on Wayland, which hid it
// at once and showed it again, over and over.
bool ListViewCards::viewportEvent(QEvent* event) {
  if (event->type() == QEvent::ToolTip) {
    event->ignore();
    return true;
  }
  return QListView::viewportEvent(event);
}

void ListViewCards::keyPressEvent(QKeyEvent* event) {
  if (m_base->handleKeyPress(event)) return;

  QListView::keyPressEvent(event);
}

void ListViewCards::mousePressEvent(QMouseEvent* event) {
  if (event->button() == Qt::MouseButton::LeftButton &&
      m_base->context() == AnimeListContext::Search) {
    const auto index = indexAt(event->pos());
    const auto anime =
        index.data(static_cast<int>(AnimeListItemDataRole::Anime)).value<const Anime*>();
    if (anime && contentFilter().blurs(*anime)) contentFilter().reveal(anime->id);
  }

  if (event->button() == Qt::MouseButton::MiddleButton) {
    const QModelIndex index = indexAt(event->pos());
    if (index.isValid()) {
      setCurrentIndex(index);
      if (m_base->context() == AnimeListContext::Search) {
        m_base->openAnimePage(index);
      } else {
        m_base->playNextEpisode(index);
      }
      return;
    }
  }

  QListView::mousePressEvent(event);
}

void ListViewCards::paintEvent(QPaintEvent* event) {
  if (model() && model()->rowCount() == 0) {
    paintEmptyListText(this, tr("No items found."));
  }

  QListView::paintEvent(event);
}

void ListViewCards::wheelEvent(QWheelEvent* event) {
  const auto action = event->angleDelta().y() > 0 ? QScrollBar::SliderSingleStepSub
                                                  : QScrollBar::SliderSingleStepAdd;
  verticalScrollBar()->triggerAction(action);
  event->accept();
}

}  // namespace gui
