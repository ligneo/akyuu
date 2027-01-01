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

#include "theme.hpp"

#include <QApplication>
#include <QKeyEvent>
#include <QMenu>
#include <QMenuBar>
#include <QPalette>
#include <QProxyStyle>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <memory>

#include "akyuu/settings.hpp"
#include "base/file.hpp"
#include "base/string.hpp"
#include "gui/utils/svg_icon_engine.hpp"

namespace gui {

Theme::Theme() : QObject() {}

const QIcon& Theme::getIcon(const QString& key, const QString& extension, bool useSvgIconEngine) {
  if (!m_icons.contains(key)) {
    if (extension == "svg" && useSvgIconEngine) {
      m_icons[key] = QIcon(new SvgIconEngine(key));
    } else {
      m_icons[key] = QIcon(u":/icons/%1.%2"_s.arg(key, extension));
    }
  }

  return m_icons[key];
}

namespace {

// Fusion underlines the shortcut letters of menus and buttons all the time, which reads as a
// broken font. As in Plasma, they show while Alt is held down.
class FusionStyle final : public QProxyStyle {
public:
  FusionStyle() : QProxyStyle(QStyleFactory::create(u"fusion"_s)) {
    qApp->installEventFilter(this);
  }

  int styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget,
                QStyleHintReturn* returnData) const override {
    if (hint == SH_UnderlineShortcut) return m_altHeld ? 1 : 0;
    return QProxyStyle::styleHint(hint, option, widget, returnData);
  }

protected:
  bool eventFilter(QObject* object, QEvent* event) override {
    switch (event->type()) {
      case QEvent::KeyPress:
      case QEvent::KeyRelease:
        if (static_cast<QKeyEvent*>(event)->key() == Qt::Key_Alt) {
          setAltHeld(event->type() == QEvent::KeyPress);
        }
        break;
      // Alt+Tab leaves without a release
      case QEvent::ApplicationDeactivate:
        setAltHeld(false);
        break;
      default:
        break;
    }
    return QProxyStyle::eventFilter(object, event);
  }

private:
  void setAltHeld(const bool held) {
    if (held == m_altHeld) return;
    m_altHeld = held;
    for (const auto window : QApplication::topLevelWidgets()) {
      for (const auto menuBar : window->findChildren<QMenuBar*>()) menuBar->update();
      if (qobject_cast<QMenu*>(window)) window->update();
    }
  }

  bool m_altHeld = false;
};

// The owl on a night sky: deep purple surfaces, the owl's purple for selections, lavender for
// links and amber, its eyes, for accents. See also `styles/akyuu.qss`.
QPalette akyuuPalette() {
  const QColor night{0x1b, 0x17, 0x26};
  const QColor deep{0x15, 0x12, 0x1f};
  const QColor raised{0x26, 0x20, 0x36};
  const QColor text{0xec, 0xe8, 0xf5};
  const QColor muted{0x8f, 0x86, 0xa8};
  const QColor purple{0x7a, 0x5c, 0xc4};
  const QColor lavender{0xc9, 0xb8, 0xf0};
  const QColor amber{0xf4, 0xb7, 0x3a};

  QPalette palette;
  palette.setColor(QPalette::Window, night);
  palette.setColor(QPalette::WindowText, text);
  palette.setColor(QPalette::Base, deep);
  palette.setColor(QPalette::AlternateBase, QColor{0x22, 0x1d, 0x32});
  palette.setColor(QPalette::Text, text);
  palette.setColor(QPalette::PlaceholderText, muted);
  palette.setColor(QPalette::Button, raised);
  palette.setColor(QPalette::ButtonText, text);
  palette.setColor(QPalette::BrightText, amber);
  palette.setColor(QPalette::ToolTipBase, QColor{0x2a, 0x22, 0x40});
  palette.setColor(QPalette::ToolTipText, text);
  palette.setColor(QPalette::Highlight, purple);
  palette.setColor(QPalette::HighlightedText, Qt::white);
  palette.setColor(QPalette::Link, lavender);
  palette.setColor(QPalette::LinkVisited, amber);
  palette.setColor(QPalette::Accent, purple);
  palette.setColor(QPalette::Light, QColor{0x3a, 0x31, 0x50});
  palette.setColor(QPalette::Midlight, QColor{0x30, 0x28, 0x44});
  palette.setColor(QPalette::Mid, QColor{0x22, 0x1c, 0x30});
  palette.setColor(QPalette::Dark, QColor{0x10, 0x0d, 0x17});
  palette.setColor(QPalette::Shadow, Qt::black);

  for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
    palette.setColor(QPalette::Disabled, role, QColor{0x6b, 0x63, 0x80});
  }
  palette.setColor(QPalette::Disabled, QPalette::Highlight, raised);

  return palette;
}

// The same owl by day: pale lavender surfaces, the night sky's purple for text, the owl's purple
// for selections and amber for accents. See also `styles/akyuu-light.qss`.
QPalette akyuuLightPalette() {
  const QColor day{0xf6, 0xf3, 0xfb};
  const QColor paper{0xfb, 0xfa, 0xff};
  const QColor raised{0xec, 0xe6, 0xf6};
  const QColor text{0x2a, 0x23, 0x40};
  const QColor muted{0x7d, 0x73, 0x96};
  const QColor purple{0x7a, 0x5c, 0xc4};
  const QColor deepPurple{0x5e, 0x43, 0xa8};
  const QColor amber{0xb7, 0x7c, 0x0c};

  QPalette palette;
  palette.setColor(QPalette::Window, day);
  palette.setColor(QPalette::WindowText, text);
  palette.setColor(QPalette::Base, paper);
  palette.setColor(QPalette::AlternateBase, QColor{0xf1, 0xec, 0xf8});
  palette.setColor(QPalette::Text, text);
  palette.setColor(QPalette::PlaceholderText, muted);
  palette.setColor(QPalette::Button, raised);
  palette.setColor(QPalette::ButtonText, text);
  palette.setColor(QPalette::BrightText, amber);
  palette.setColor(QPalette::ToolTipBase, Qt::white);
  palette.setColor(QPalette::ToolTipText, text);
  palette.setColor(QPalette::Highlight, purple);
  palette.setColor(QPalette::HighlightedText, Qt::white);
  palette.setColor(QPalette::Link, deepPurple);
  palette.setColor(QPalette::LinkVisited, amber);
  palette.setColor(QPalette::Accent, purple);
  palette.setColor(QPalette::Light, Qt::white);
  palette.setColor(QPalette::Midlight, QColor{0xf0, 0xeb, 0xf8});
  palette.setColor(QPalette::Mid, QColor{0xd9, 0xd0, 0xea});
  palette.setColor(QPalette::Dark, QColor{0xb9, 0xad, 0xd2});
  palette.setColor(QPalette::Shadow, QColor{0x8a, 0x7f, 0xa3});

  for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
    palette.setColor(QPalette::Disabled, role, QColor{0xa9, 0x9f, 0xbd});
  }
  palette.setColor(QPalette::Disabled, QPalette::Highlight, raised);

  return palette;
}

// Fusion's own light colors
QPalette lightPalette() {
  const std::unique_ptr<QStyle> fusion{QStyleFactory::create(u"fusion"_s)};
  return fusion->standardPalette();
}

// Neutral dark colors that match `styles/dark.qss`
QPalette darkPalette() {
  const QColor window{0x2b, 0x2b, 0x2b};
  const QColor base{0x1c, 0x1c, 0x1c};
  const QColor button{0x35, 0x35, 0x35};
  const QColor text{0xe6, 0xe6, 0xe6};
  const QColor highlight{0x3d, 0x7a, 0xc4};

  QPalette palette;
  palette.setColor(QPalette::Window, window);
  palette.setColor(QPalette::WindowText, text);
  palette.setColor(QPalette::Base, base);
  palette.setColor(QPalette::AlternateBase, QColor{0x24, 0x24, 0x24});
  palette.setColor(QPalette::Text, text);
  palette.setColor(QPalette::PlaceholderText, QColor{0x8c, 0x8c, 0x8c});
  palette.setColor(QPalette::Button, button);
  palette.setColor(QPalette::ButtonText, text);
  palette.setColor(QPalette::BrightText, Qt::white);
  palette.setColor(QPalette::ToolTipBase, button);
  palette.setColor(QPalette::ToolTipText, text);
  palette.setColor(QPalette::Highlight, highlight);
  palette.setColor(QPalette::HighlightedText, Qt::white);
  palette.setColor(QPalette::Link, QColor{0x6c, 0xa8, 0xf0});
  palette.setColor(QPalette::LinkVisited, QColor{0xa8, 0x8c, 0xf0});
  palette.setColor(QPalette::Accent, highlight);
  palette.setColor(QPalette::Light, QColor{0x4a, 0x4a, 0x4a});
  palette.setColor(QPalette::Midlight, QColor{0x40, 0x40, 0x40});
  palette.setColor(QPalette::Mid, QColor{0x24, 0x24, 0x24});
  palette.setColor(QPalette::Dark, QColor{0x14, 0x14, 0x14});
  palette.setColor(QPalette::Shadow, Qt::black);

  for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
    palette.setColor(QPalette::Disabled, role, QColor{0x6e, 0x6e, 0x6e});
  }

  return palette;
}

// Dark variants such as Adwaita-Dark draw their own dark colors whatever the palette says, which
// left dark boxes on a light window. A picked scheme switches to the other variant if installed.
// `baseStyle` is the style behind a proxy such as qt6ct's.
QString schemeStyle(const QString& style, const QString& baseStyle, const Qt::ColorScheme scheme) {
  static const auto darkSuffix = u"-dark"_s;
  const bool isDarkVariant = baseStyle.endsWith(darkSuffix, Qt::CaseInsensitive);

  QString variant;
  if (scheme == Qt::ColorScheme::Light && isDarkVariant) {
    variant = baseStyle.chopped(darkSuffix.size());
  } else if (scheme == Qt::ColorScheme::Dark && !isDarkVariant) {
    variant = baseStyle + darkSuffix;
  }

  if (!variant.isEmpty() && QStyleFactory::keys().contains(variant, Qt::CaseInsensitive)) {
    return variant;
  }
  return style;
}

}  // namespace

bool Theme::isAkyuuStyle() const {
  return QString::fromStdString(akyuu::settings.appStyle())
             .compare(akyuu::Settings::kAppStyleAkyuu, Qt::CaseInsensitive) == 0;
}

bool Theme::isFusion() const {
  return m_fusion;
}

// Akyuu stays dark by default; only an explicit Light turns it into the daytime colors
bool Theme::isAkyuuLight() const {
  return akyuu::settings.appColorScheme() == Qt::ColorScheme::Light;
}

// Platform themes such as qt6ct ignore the requested color scheme and keep their own palette,
// which turned "Light" into light text on a light background. When the platform palette does not
// match the picked scheme, the scheme brings its own colors. Styles that draw their own colors,
// such as Kvantum, keep them.
QPalette Theme::schemePalette() const {
  const auto isDarkPalette = [](const QPalette& palette) {
    return palette.color(QPalette::WindowText).lightness() >
           palette.color(QPalette::Window).lightness();
  };

  switch (akyuu::settings.appColorScheme()) {
    case Qt::ColorScheme::Light:
      return isDarkPalette(m_systemPalette) ? lightPalette() : m_systemPalette;
    case Qt::ColorScheme::Dark:
      return isDarkPalette(m_systemPalette) ? m_systemPalette : darkPalette();
    default:
      return m_systemPalette;
  }
}

void Theme::applyStyle() {
  m_roundedCorners = akyuu::settings.appRoundedCorners();

  // Remember the platform's style and palette, so that they can be restored later on.
  if (m_systemStyle.isEmpty()) {
    m_systemStyle = qApp->style()->name();
    const auto proxy = qobject_cast<QProxyStyle*>(qApp->style());
    m_systemBaseStyle = proxy && proxy->baseStyle() ? proxy->baseStyle()->name() : m_systemStyle;
  }
  if (!m_hasSystemPalette) {
    m_systemPalette = qApp->palette();
    m_hasSystemPalette = true;
  }

  const bool akyuuStyle = isAkyuuStyle();
  const bool akyuuLight = akyuuStyle && isAkyuuLight();

  // Akyuu's style is dark unless Light is picked; the color scheme setting applies to the others.
  qApp->styleHints()->setColorScheme(
      akyuuStyle ? (akyuuLight ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark)
                 : akyuu::settings.appColorScheme());

  auto style = QString::fromStdString(akyuu::settings.appStyle());
  if (style.compare(akyuu::Settings::kAppStyleSystem, Qt::CaseInsensitive) == 0) {
    style = schemeStyle(m_systemStyle, m_systemBaseStyle, akyuu::settings.appColorScheme());
  } else if (akyuuStyle) {
    style = u"fusion"_s;
  }
  m_fusion = style.compare(u"fusion"_s, Qt::CaseInsensitive) == 0;
  if (m_fusion) {
    qApp->setStyle(new FusionStyle);
  } else if (qApp->style()->name().compare(style, Qt::CaseInsensitive) != 0) {
    qApp->setStyle(style);
  }

  qApp->setPalette(akyuuLight   ? akyuuLightPalette()
                   : akyuuStyle ? akyuuPalette()
                                : schemePalette());

  // Our stylesheets are written for Fusion, other styles look better without them.
  if (style.compare("fusion", Qt::CaseInsensitive) == 0) {
    const QString mainStylesheet = readStylesheet("main");
    const QString themeStylesheet = readStylesheet(akyuuLight   ? "akyuu-light"
                                                   : akyuuStyle ? "akyuu"
                                                   : isDark()   ? "dark"
                                                                : "light");
    // Square corners for what the stylesheets round, the rest being drawn with `cornerRadius`
    const QString squareStylesheet =
        m_roundedCorners ? QString{}
                         : u"QMainWindow > QToolBar QLineEdit, QTabBar QLabel#tabCounter, "
                           u"QTreeWidget#navigation::item, QFrame#profileTile "
                           u"{ border-radius: 0px; }"_s;
    qApp->setStyleSheet(mainStylesheet + themeStylesheet + squareStylesheet);
  } else {
    qApp->setStyleSheet({});
  }

  // What is drawn by hand follows a change of the corners only when it is drawn again
  for (const auto widget : QApplication::allWidgets()) widget->update();
}

qreal Theme::cornerRadius(const qreal radius) const {
  return m_roundedCorners ? radius : 0;
}

void Theme::initStyle() {
  applyStyle();

  connect(qApp->styleHints(), &QStyleHints::colorSchemeChanged, this,
          [](Qt::ColorScheme scheme) { qApp->styleHints()->setColorScheme(scheme); });
}

bool Theme::isDark() const {
  if (isAkyuuStyle()) return !isAkyuuLight();

  // The palette follows a picked scheme, see `schemePalette`
  switch (akyuu::settings.appColorScheme()) {
    case Qt::ColorScheme::Light:
      return false;
    case Qt::ColorScheme::Dark:
      return true;
    default:
      break;
  }

  const auto colorScheme = qApp->styleHints()->colorScheme();

  // Some platform themes (e.g. qt6ct) provide a palette without reporting a color scheme
  if (colorScheme == Qt::ColorScheme::Unknown) {
    const auto palette = qApp->palette();
    return palette.color(QPalette::WindowText).lightness() >
           palette.color(QPalette::Window).lightness();
  }

  return colorScheme == Qt::ColorScheme::Dark;
}

QString Theme::readStylesheet(const QString& name) const {
  return base::readFile(u":/styles/%1.qss"_s.arg(name));
}

QColor Theme::errorColor() {
  return QColor(0xe5, 0x39, 0x35);  // Red 600
}

QColor Theme::successColor() {
  return QColor(0x43, 0xa0, 0x47);  // Green 600
}

QColor Theme::warningColor() {
  return QColor(0xfb, 0x8c, 0x00);  // Orange 600
}

}  // namespace gui
