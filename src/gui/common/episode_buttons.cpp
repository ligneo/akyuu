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

#include "episode_buttons.hpp"

#include <QGuiApplication>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QScrollBar>
#include <QStyleHints>
#include <QToolTip>
#include <algorithm>
#include <utility>

#include "gui/models/anime_list_model.hpp"
#include "gui/utils/painter_state_saver.hpp"
#include "gui/utils/theme.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"

namespace gui {

EpisodeButtons::EpisodeButtons(QAbstractItemView* view, BarRect barRect)
    : QObject(view), m_view(view), m_barRect(std::move(barRect)) {
  const auto viewport = m_view->viewport();
  viewport->setAttribute(Qt::WA_Hover);
  viewport->installEventFilter(this);

  // Scrolling moves what is already painted, and the row under the pointer changes with it
  const auto update = [this]() {
    setPointer(m_pointer);
    m_view->viewport()->update();
  };
  connect(m_view->verticalScrollBar(), &QScrollBar::valueChanged, this, update);
  connect(m_view->horizontalScrollBar(), &QScrollBar::valueChanged, this, update);
  connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, update);
}

void EpisodeButtons::paint(QPainter* painter, const QStyleOption& option,
                           const QModelIndex& index) const {
  const auto hot = hotIndex();
  if (!hot.isValid() || hot.row() != index.row()) return;

  const auto layout = layoutFor(index);
  const int pointed = m_pointer ? layout.stepAt(*m_pointer) : 0;
  // The style sheet of the list replaces the highlight in its palette with one that is made for
  // whole rows, and hardly visible on a button
  const auto palette = QGuiApplication::palette();

  const PainterStateSaver painterStateSaver(painter);
  painter->setPen(Qt::NoPen);

  const auto paintButton = [&](const QRect& rect, const int step) {
    if (rect.isEmpty()) return;
    const bool isPointed = pointed == step;

    // As round as the ends of the bar, see `paintProgressBar`
    const auto radius = theme.cornerRadius(std::min(6.0, rect.height() / 2.0));
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(isPointed ? palette.accent() : option.palette.button());
    painter->drawRoundedRect(rect, radius, radius);

    // The sign is made of whole pixels, so that it is as sharp as the text
    const int thickness = std::max(1, rect.height() / 9);
    const int length = std::max(5, rect.height() / 2 / 2 * 2 + thickness % 2);
    const auto color = isPointed ? palette.highlightedText() : option.palette.buttonText();
    const auto bar = [&rect](const int width, const int height) {
      return QRect{rect.left() + (rect.width() - width) / 2,
                   rect.top() + (rect.height() - height) / 2, width, height};
    };
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->fillRect(bar(length, thickness), color);
    if (step > 0) painter->fillRect(bar(thickness, length), color);
  };

  paintButton(layout.minus, -1);
  paintButton(layout.plus, 1);
}

bool EpisodeButtons::eventFilter(QObject* object, QEvent* event) {
  const auto isLeftButton = [event]() {
    return static_cast<QMouseEvent*>(event)->button() == Qt::MouseButton::LeftButton;
  };
  const auto position = [event]() {
    return static_cast<QSinglePointEvent*>(event)->position().toPoint();
  };

  switch (event->type()) {
    case QEvent::HoverEnter:
    case QEvent::HoverMove:
      setPointer(position());
      break;

    case QEvent::HoverLeave:
      setPointer(std::nullopt);
      break;

    // The view gets none of the events of a click on a button, or it would select by dragging,
    // edit the score or run the double click action as well
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
      if (isLeftButton() && press(position())) return true;
      break;

    case QEvent::MouseMove:
      if (m_isDown) return true;
      break;

    case QEvent::MouseButtonRelease:
      if (isLeftButton() && release(position())) return true;
      break;

    case QEvent::ToolTip: {
      const auto helpEvent = static_cast<QHelpEvent*>(event);
      if (showToolTip(helpEvent->pos(), helpEvent->globalPos())) return true;
      break;
    }

    default:
      break;
  }

  return QObject::eventFilter(object, event);
}

bool EpisodeButtons::hasSeveralSelected() const {
  const auto selection = m_view->selectionModel()->selection();
  return std::ranges::any_of(selection, [&selection](const QItemSelectionRange& range) {
    return range.top() != range.bottom() || range.top() != selection.front().top();
  });
}

QModelIndex EpisodeButtons::hotIndex() const {
  if (hasSeveralSelected()) return {};

  if (m_pointer) {
    if (const auto index = m_view->indexAt(*m_pointer); index.isValid()) return index;
  }

  const auto selection = m_view->selectionModel()->selection();
  return selection.isEmpty() ? QModelIndex{} : QModelIndex{selection.front().topLeft()};
}

EpisodeButtonLayout EpisodeButtons::layoutFor(const QModelIndex& index) const {
  const auto item =
      index.data(static_cast<int>(AnimeListItemDataRole::Anime)).value<const Anime*>();
  const auto entry =
      index.data(static_cast<int>(AnimeListItemDataRole::ListEntry)).value<const ListEntry*>();
  if (!item || !entry) return {};

  return episodeButtonLayout(m_barRect(index), *entry, item->episode_count);
}

EpisodeButtons::Button EpisodeButtons::buttonAt(const QPoint& pos) const {
  if (hasSeveralSelected()) return {};

  const auto index = m_view->indexAt(pos);
  if (!index.isValid()) return {};

  return {.index = index, .step = layoutFor(index).stepAt(pos)};
}

// Whether a click belongs to the one before it. The first click can move the anime, as the list may
// be sorted by progress or by the last update, and leave another one under the pointer.
bool EpisodeButtons::isRepeatedClick(const QPoint& pos) const {
  const auto hints = QGuiApplication::styleHints();
  return m_lastClick.isValid() && !m_lastClick.hasExpired(hints->mouseDoubleClickInterval()) &&
         (pos - m_lastClickPos).manhattanLength() <= hints->mouseDoubleClickDistance();
}

void EpisodeButtons::setPointer(const std::optional<QPoint>& pos) {
  const auto viewport = m_view->viewport();

  const auto updateBar = [this, viewport]() {
    if (const auto index = hotIndex(); index.isValid()) viewport->update(m_barRect(index));
  };
  updateBar();
  m_pointer = pos;
  updateBar();

  if (m_pointer && buttonAt(*m_pointer).step) {
    viewport->setCursor(Qt::PointingHandCursor);
  } else {
    viewport->unsetCursor();
  }
}

bool EpisodeButtons::press(const QPoint& pos) {
  m_isRepeated = isRepeatedClick(pos);
  if (!m_isRepeated) m_pressed = buttonAt(pos);

  m_isDown = m_pressed.step != 0;
  if (m_isDown && m_pressed.index.isValid()) m_view->setCurrentIndex(m_pressed.index);
  return m_isDown;
}

bool EpisodeButtons::release(const QPoint& pos) {
  if (!std::exchange(m_isDown, false)) return false;

  // Moving away before letting go takes the click back, as with other buttons
  const auto button = buttonAt(pos);
  const bool isOnButton = button.index == m_pressed.index && button.step == m_pressed.step;

  if (m_isRepeated || isOnButton) {
    m_lastClick.start();
    m_lastClickPos = pos;
    if (m_pressed.index.isValid()) emit clicked(m_pressed.index, m_pressed.step);
  }

  // The button may be gone now, or the anime may have moved
  setPointer(pos);
  return true;
}

bool EpisodeButtons::showToolTip(const QPoint& pos, const QPoint& globalPos) const {
  const auto button = buttonAt(pos);
  if (!button.step) return false;

  const auto layout = layoutFor(button.index);
  const auto text = button.step > 0 ? tr("+1 episode") : tr("-1 episode");
  QToolTip::showText(globalPos, text, m_view->viewport(),
                     button.step > 0 ? layout.plus : layout.minus);
  return true;
}

}  // namespace gui
