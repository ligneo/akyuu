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

#include "header_view.hpp"

#include <QPainter>
#include <QStyle>
#include <QStyleOption>
#include <QTreeView>

namespace gui {

HeaderView::HeaderView(QWidget* parent) : QHeaderView(Qt::Horizontal, parent) {}

void HeaderView::install(QTreeView* view) {
  const auto* previous = view->header();

  const auto header = new HeaderView(view);
  header->setSectionsMovable(previous->sectionsMovable());
  header->setStretchLastSection(previous->stretchLastSection());
  header->setDefaultAlignment(previous->defaultAlignment());

  view->setHeader(header);
}

void HeaderView::paintSection(QPainter* painter, const QRect& rect, const int logicalIndex) const {
  QStyleOptionHeaderV2 option;
  initStyleOption(&option);
  option.rect = rect;
  initStyleOptionForIndex(&option, logicalIndex);

  if (!rect.isValid() || option.sortIndicator == QStyleOptionHeader::None) {
    QHeaderView::paintSection(painter, rect, logicalIndex);
    return;
  }

  constexpr int kGap = 4;

  const bool isArrowOnLeft = option.direction == Qt::RightToLeft;
  const auto arrow = style()->subElementRect(QStyle::SE_HeaderArrow, &option, this);
  auto label = style()->subElementRect(QStyle::SE_HeaderLabel, &option, this);

  // What the label has to give up for the arrow. A centered one gives it up on both sides, so that
  // it stays over the values below it.
  const int room = isArrowOnLeft ? arrow.right() + 1 + kGap - label.left()
                                 : label.right() + 1 + kGap - arrow.left();
  if (room > 0) {
    const bool isCentered = option.textAlignment & Qt::AlignHCenter;
    if (isCentered || isArrowOnLeft) label.setLeft(label.left() + room);
    if (isCentered || !isArrowOnLeft) label.setRight(label.right() - room);
  }

  const auto draw = [&](const QRect& part, const auto& with) {
    auto partOption = option;
    partOption.rect = part;
    if (part.isValid()) with(partOption);
  };

  painter->save();
  painter->setClipRect(rect);
  draw(rect,
       [&](const auto& o) { style()->drawControl(QStyle::CE_HeaderSection, &o, painter, this); });
  draw(label,
       [&](const auto& o) { style()->drawControl(QStyle::CE_HeaderLabel, &o, painter, this); });
  draw(arrow, [&](const auto& o) {
    style()->drawPrimitive(QStyle::PE_IndicatorHeaderArrow, &o, painter, this);
  });
  painter->restore();
}

}  // namespace gui
