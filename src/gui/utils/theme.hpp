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

#pragma once

#include <QColor>
#include <QHash>
#include <QIcon>
#include <QObject>
#include <QPalette>

namespace gui {

class Theme final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(Theme)

public:
  Theme();

  const QIcon& getIcon(const QString& key, const QString& extension = QString{u"svg"},
                       bool useSvgIconEngine = true);
  void applyStyle();
  void initStyle();
  bool isDark() const;
  // The radius of a round corner, or none when the corners are set to be square
  qreal cornerRadius(const qreal radius) const;

  static QColor errorColor();
  static QColor successColor();
  static QColor warningColor();
  bool isFusion() const;

private:
  bool isAkyuuStyle() const;
  bool isAkyuuLight() const;
  QPalette schemePalette() const;
  QString readStylesheet(const QString& name) const;

  QHash<QString, QIcon> m_icons;
  QString m_systemStyle;
  QString m_systemBaseStyle;
  QPalette m_systemPalette;
  bool m_hasSystemPalette = false;
  bool m_roundedCorners = true;
  bool m_fusion = false;
};

inline Theme theme;

}  // namespace gui
