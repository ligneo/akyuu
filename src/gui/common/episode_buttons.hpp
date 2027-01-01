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

#pragma once

#include <QAbstractItemView>
#include <QBrush>
#include <QElapsedTimer>
#include <QObject>
#include <QPersistentModelIndex>
#include <QPoint>
#include <QStyleOption>
#include <functional>
#include <optional>

#include "gui/common/episode_button_layout.hpp"

namespace gui {

// v1's - and + buttons on the progress bar, for the row under the pointer or else the selected one.
// With several rows selected there are none, as it would not be clear which of them they change.
class EpisodeButtons final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(EpisodeButtons)

public:
  // Returns the rectangle of the progress bar in the viewport, empty when it is not shown
  using BarRect = std::function<QRect(const QModelIndex&)>;

  EpisodeButtons(QAbstractItemView* view, BarRect barRect);
  ~EpisodeButtons() = default;

  // Fills the buttons with `fill` until they are pointed at. Returns what they leave for the
  // progress bar, which is all of it on the other rows.
  QRect paint(QPainter* painter, const QStyleOption& option, const QModelIndex& index,
              const QBrush& fill) const;

signals:
  void clicked(const QModelIndex& index, const int step);

protected:
  bool eventFilter(QObject* object, QEvent* event) override;

private:
  struct Button {
    QPersistentModelIndex index;
    int step = 0;
  };

  bool hasSeveralSelected() const;
  QModelIndex hotIndex() const;
  EpisodeButtonLayout layoutFor(const QModelIndex& index) const;
  Button buttonAt(const QPoint& pos) const;
  bool isRepeatedClick(const QPoint& pos) const;
  void setPointer(const std::optional<QPoint>& pos);
  bool press(const QPoint& pos);
  bool release(const QPoint& pos);
  bool showToolTip(const QPoint& pos, const QPoint& globalPos) const;

  QAbstractItemView* m_view = nullptr;
  BarRect m_barRect;
  std::optional<QPoint> m_pointer;

  Button m_pressed;
  bool m_isDown = false;
  bool m_isRepeated = false;
  QElapsedTimer m_lastClick;
  QPoint m_lastClickPos;
};

}  // namespace gui
