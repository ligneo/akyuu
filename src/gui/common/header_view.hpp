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

#include <QHeaderView>

class QTreeView;

namespace gui {

// Draws the sort arrow next to the label. Styles draw it over the end of a label that reaches the
// edge of its column, which those aligned to the right always do.
class HeaderView final : public QHeaderView {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(HeaderView)

public:
  explicit HeaderView(QWidget* parent);
  ~HeaderView() override = default;

  // Takes the place of the header that the view has, so it has to come before its other settings
  static void install(QTreeView* view);

protected:
  void paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const override;
};

}  // namespace gui
