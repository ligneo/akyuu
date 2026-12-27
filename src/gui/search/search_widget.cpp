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

#include "search_widget.hpp"

#include <QAbstractItemView>
#include <QActionGroup>
#include <QLabel>
#include <QLineEdit>
#include <QStyle>
#include <QStyleOptionComboBox>
#include <QToolBar>
#include <QToolButton>

#include "akyuu/session.hpp"
#include "gui/common/anime_list_context.hpp"
#include "gui/common/anime_list_view.hpp"
#include "gui/common/anime_list_view_cards.hpp"
#include "gui/common/content_rules_widget.hpp"
#include "gui/main/main_window.hpp"
#include "gui/models/anime_list_model.hpp"
#include "gui/models/anime_list_proxy_model.hpp"
#include "gui/utils/content_filter.hpp"
#include "gui/utils/format.hpp"
#include "gui/utils/theme.hpp"
#include "gui/utils/title_filter.hpp"
#include "media/anime.hpp"
#include "media/anime_season.hpp"
#include "sync/anilist/anilist.hpp"
#include "sync/kitsu/kitsu.hpp"
#include "sync/myanimelist/myanimelist.hpp"
#include "sync/service.hpp"

namespace {

// Let filters shrink to an ellipsis and arrow while keeping full labels in the popup.
class SearchFilter final : public gui::ComboBox {
public:
  explicit SearchFilter(QWidget* parent) : ComboBox(parent) {}

  QSize minimumSizeHint() const override {
    QStyleOptionComboBox option;
    initStyleOption(&option);
    const auto size = style()->sizeFromContents(
        QStyle::CT_ComboBox, &option,
        {fontMetrics().horizontalAdvance(QStringLiteral("…")), fontMetrics().height()}, this);
    return {size.width(), ComboBox::minimumSizeHint().height()};
  }

  void showPopup() override {
    view()->setMinimumWidth(sizeHint().width());
    ComboBox::showPopup();
  }
};

std::optional<services::SearchSort> toSearchSort(gui::AnimeListModel::Column column) {
  // clang-format off
  switch (column) {
    case gui::AnimeListModel::COLUMN_TITLE: return services::SearchSort::Title;
    case gui::AnimeListModel::COLUMN_DURATION: return services::SearchSort::Duration;
    case gui::AnimeListModel::COLUMN_AVERAGE: return services::SearchSort::Score;
    case gui::AnimeListModel::COLUMN_TYPE: return services::SearchSort::Type;
    case gui::AnimeListModel::COLUMN_SEASON: return services::SearchSort::StartDate;
    default: return std::nullopt;
  }
  // clang-format on
}

}  // namespace

namespace gui {

SearchWidget::SearchWidget(QWidget* parent)
    : PageWidget(parent),
      m_model(new AnimeListModel(this)),
      m_proxyModel(new AnimeListProxyModel(this)),
      m_comboYear(new SearchFilter(this)),
      m_comboSeason(new SearchFilter(this)),
      m_comboType(new SearchFilter(this)),
      m_comboStatus(new SearchFilter(this)),
      m_comboListStatus(new SearchFilter(this)),
      m_sortMenu(new QMenu(this)),
      m_viewMenu(new QMenu(this)) {
  m_proxyModel->setContentFilter(true);
  m_proxyModel->sort(akyuu::session.searchListSortColumn(), akyuu::session.searchListSortOrder());

  // Search starts unfiltered. Filters left over from a previous run would quietly turn a general
  // search into a narrow one, with nothing on screen to say why nothing was found.
  static const auto filterValue = [](QComboBox* combo, int index) {
    const auto data = index > -1 ? combo->itemData(index) : QVariant{};
    return data.isValid() ? std::optional<int>{data.toInt()} : std::nullopt;
  };

  // Clearing a filter is possible with Escape or a right-click, but nothing says so. Every filter
  // gets a visible way out.
  static const auto addAnyItem = [](QComboBox* combo, const QString& text) {
    combo->addItem(text, QVariant{});
  };

  auto filtersLayout = new QHBoxLayout();
  filtersLayout->setSpacing(4);
  m_toolbarLayout->insertLayout(0, filtersLayout);

  // Year
  {
    m_comboYear->setPlaceholderText("Year");
    addAnyItem(m_comboYear, tr("Any year"));
    for (int year = QDate::currentDate().year() + 1; year >= 1940; --year) {
      m_comboYear->addItem(QString::number(year), year);
    }
    connect(m_comboYear, &QComboBox::currentIndexChanged, this, [this](int index) {
      m_proxyModel->setYearFilter(filterValue(m_comboYear, index));
      performSearch();
    });
    filtersLayout->addWidget(m_comboYear);
  }

  // Season
  {
    m_comboSeason->setPlaceholderText("Season");
    addAnyItem(m_comboSeason, tr("Any season"));
    const auto seasons = {
        anime::SeasonName::Winter,
        anime::SeasonName::Spring,
        anime::SeasonName::Summer,
        anime::SeasonName::Fall,
    };
    for (const auto season : seasons) {
      m_comboSeason->addItem(formatSeasonName(season), static_cast<int>(season));
    }
    connect(m_comboSeason, &QComboBox::currentIndexChanged, this, [this](int index) {
      m_proxyModel->setSeasonFilter(filterValue(m_comboSeason, index));
      performSearch();
    });
    filtersLayout->addWidget(m_comboSeason);
  }

  // Type
  {
    m_comboType->setPlaceholderText("Type");
    addAnyItem(m_comboType, tr("Any type"));
    for (const auto type : anime::kTypes) {
      m_comboType->addItem(formatType(type), static_cast<int>(type));
    }
    connect(m_comboType, &QComboBox::currentIndexChanged, this, [this](int index) {
      m_proxyModel->setTypeFilter(filterValue(m_comboType, index));
      performSearch();
    });
    filtersLayout->addWidget(m_comboType);
  }

  // Status
  {
    m_comboStatus->setPlaceholderText("Status");
    addAnyItem(m_comboStatus, tr("Any status"));
    for (const auto status : anime::kStatuses) {
      m_comboStatus->addItem(formatStatus(status), static_cast<int>(status));
    }
    connect(m_comboStatus, &QComboBox::currentIndexChanged, this, [this](int index) {
      m_proxyModel->setStatusFilter(filterValue(m_comboStatus, index));
      performSearch();
    });
    filtersLayout->addWidget(m_comboStatus);
  }

  // List status
  {
    m_comboListStatus->setPlaceholderText("List status");
    addAnyItem(m_comboListStatus, tr("Any list status"));
    for (const auto status : anime::list::kStatuses) {
      m_comboListStatus->addItem(formatListStatus(status), static_cast<int>(status));
    }
    connect(m_comboListStatus, &QComboBox::currentIndexChanged, this, [this](int index) {
      m_proxyModel->setListStatusFilter({
          .status = filterValue(m_comboListStatus, index),
      });
    });
    filtersLayout->addWidget(m_comboListStatus);
  }

  // Types and genres, kept with the settings rather than reset like the filters above: they say
  // what to leave out everywhere, not what to look for this time. The Type box asks the service
  // for one type, these hide what came back, so the two can leave nothing and "N hidden" says why.
  {
    const auto button = new QToolButton(this);
    button->setIcon(theme.getIcon("filter_list"));
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setPopupMode(QToolButton::InstantPopup);
    button->setMenu(createFiltersMenu(this));
    filtersLayout->addWidget(button);

    // A title left out by the content settings would otherwise just be missing from the results
    m_labelHidden = new QLabel(this);
    m_labelHidden->setEnabled(false);
    m_labelHidden->setToolTip(tr("Hidden by Settings > Application > Content"));
    filtersLayout->addWidget(m_labelHidden);

    const auto update = [this, button]() {
      button->setText(filtersButtonText());
      const auto hidden = m_proxyModel->contentHiddenCount();
      m_labelHidden->setText(hidden > 0 ? tr("%1 hidden").arg(hidden) : QString{});
    };
    update();
    connect(&contentFilter(), &ContentFilter::changed, this, update);
    connect(m_proxyModel, &QAbstractItemModel::rowsInserted, this, update);
    connect(m_proxyModel, &QAbstractItemModel::rowsRemoved, this, update);
    connect(m_proxyModel, &QAbstractItemModel::modelReset, this, update);
  }

  // Toolbar
  {
    const auto actionSort = new QAction(theme.getIcon("sort"), tr("Sort"), this);
    const auto actionView = new QAction(theme.getIcon("grid_view"), tr("View"), this);
    const auto actionMore = new QAction(theme.getIcon("more_horiz"), tr("More"), this);
    m_toolbar->addAction(actionSort);
    m_toolbar->addAction(actionView);
    m_toolbar->addAction(actionMore);

    const auto sortButton = static_cast<QToolButton*>(m_toolbar->widgetForAction(actionSort));
    sortButton->setPopupMode(QToolButton::InstantPopup);
    sortButton->setMenu(m_sortMenu);

    const auto viewButton = static_cast<QToolButton*>(m_toolbar->widgetForAction(actionView));
    viewButton->setPopupMode(QToolButton::InstantPopup);
    viewButton->setMenu(m_viewMenu);
  }

  connect(m_sortMenu, &QMenu::aboutToShow, this, &SearchWidget::initSortMenu);
  connect(m_viewMenu, &QMenu::aboutToShow, this, &SearchWidget::initViewMenu);

  // List
  setViewMode(akyuu::session.searchListViewMode());

  // Search
  connect(mainWindow()->searchBox(), &QLineEdit::returnPressed, this, [this]() {
    m_typingTimer->stop();
    if (isVisible()) performSearch();  // Enter on another page is not a search
  });

  // Typing only filtered the results already on the page, which are none on a new installation,
  // so a pause in typing searches the service as well.
  // MyAnimeList answers "invalid q" to fewer than three characters
  constexpr int kTypingDelayMs = 700;
  constexpr int kTypingMinLength = 3;
  m_typingTimer = new QTimer(this);
  m_typingTimer->setSingleShot(true);
  m_typingTimer->setInterval(kTypingDelayMs);
  connect(m_typingTimer, &QTimer::timeout, this, &SearchWidget::performSearch);
  connect(mainWindow()->searchBox(), &QLineEdit::textEdited, this, [this](const QString& text) {
    if (!isVisible()) return;
    if (text.trimmed().size() >= kTypingMinLength) {
      m_typingTimer->start();
    } else {
      m_typingTimer->stop();
    }
  });

  const QList<services::Service*> services{
      services::anilist::Service::instance(),
      services::kitsu::Service::instance(),
      services::myanimelist::Service::instance(),
  };
  for (auto* service : services) {
    connect(service, &services::Service::searchCompleted, this,
            [this](const services::SearchParams& params, const QList<int>& ids) {
              const auto current = currentSearchParams();
              auto withoutType = current;
              withoutType.text = withoutEntryType(current.text);
              if (params != current && params != withoutType) return;

              m_model->addIds(ids);

              // A title copied from one service can end with a type that another one leaves out,
              // which then finds nothing (e.g. `Title Special` on AniList).
              if (params != withoutType && m_proxyModel->rowCount() == 0) {
                services::search(withoutType);
              }
            });
  }
}

void SearchWidget::saveState() {
  akyuu::session.setSearchListSortColumn(m_proxyModel->sortColumn());
  akyuu::session.setSearchListSortOrder(m_proxyModel->sortOrder());
  akyuu::session.setSearchListViewMode(m_viewMode);
}

void SearchWidget::initSortMenu() {
  using Qt::SortOrder::AscendingOrder;
  using Qt::SortOrder::DescendingOrder;

  static const QList<QPair<AnimeListModel::Column, Qt::SortOrder>> items{
      {AnimeListModel::COLUMN_TITLE, AscendingOrder},
      {AnimeListModel::COLUMN_DURATION, DescendingOrder},
      {AnimeListModel::COLUMN_AVERAGE, DescendingOrder},
      {AnimeListModel::COLUMN_TYPE, AscendingOrder},
      {AnimeListModel::COLUMN_SEASON, DescendingOrder},
      {AnimeListModel::COLUMN_STARTED, DescendingOrder},
  };

  const auto actionGroup = new QActionGroup(this);

  m_sortMenu->clear();

  for (const auto& [column, order] : items) {
    const auto headerData =
        m_model->headerData(column, Qt::Orientation::Horizontal, Qt::DisplayRole);

    const auto action = m_sortMenu->addAction(headerData.toString(), this, [this, column, order]() {
      if (m_listView) {
        // Sorting the proxy model doesn't update the sort indicator on the header.
        m_listView->sortByColumn(column, order);
      } else {
        m_proxyModel->sort(column, order);
      }

      const auto params = currentSearchParams();
      if (!(params.season && params.year)) {
        performSearch();
      }
    });

    action->setCheckable(true);
    action->setChecked(column == m_proxyModel->sortColumn());
    actionGroup->addAction(action);
  }
}

void SearchWidget::initViewMenu() {
  static const QList<QPair<QString, ListViewMode>> items{
      {"List", ListViewMode::List},
      {"Cards", ListViewMode::Cards},
  };

  const auto actionGroup = new QActionGroup(this);

  m_viewMenu->clear();

  for (const auto& [text, mode] : items) {
    const auto action = m_viewMenu->addAction(text, this, [this, mode]() { setViewMode(mode); });
    action->setCheckable(true);
    action->setChecked(mode == m_viewMode);
    actionGroup->addAction(action);
  }

  m_viewMenu->addSeparator();
  addAdultTitlesMenu(m_viewMenu);
}

void SearchWidget::setViewMode(ListViewMode mode) {
  if (m_listView) {
    layout()->removeWidget(m_listView);
    m_listView->deleteLater();
    m_listView = nullptr;
  }
  if (m_listViewCards) {
    layout()->removeWidget(m_listViewCards);
    m_listViewCards->deleteLater();
    m_listViewCards = nullptr;
  }

  m_viewMode = mode;

  switch (mode) {
    case ListViewMode::List:
      m_listView = new ListView(this, m_model, m_proxyModel, AnimeListContext::Search);
      layout()->addWidget(m_listView);
      m_listView->show();
      break;

    case ListViewMode::Cards:
      m_listViewCards = new ListViewCards(this, m_model, m_proxyModel, AnimeListContext::Search);
      layout()->addWidget(m_listViewCards);
      m_listViewCards->show();
      break;
  }
}

services::SearchParams SearchWidget::currentSearchParams() const {
  const auto& filters = m_proxyModel->filters();

  return {
      .text = mainWindow()->searchBox()->text(),
      .year = filters.year,
      .season = filters.season ? std::make_optional(static_cast<anime::SeasonName>(*filters.season))
                               : std::nullopt,
      .type =
          filters.type ? std::make_optional(static_cast<anime::Type>(*filters.type)) : std::nullopt,
      .status = filters.status ? std::make_optional(static_cast<anime::Status>(*filters.status))
                               : std::nullopt,
      .sort = toSearchSort(static_cast<AnimeListModel::Column>(m_proxyModel->sortColumn())),
      .sortOrder = m_proxyModel->sortOrder(),
  };
}

void SearchWidget::performSearch() {
  if (!isVisible()) return;

  const auto params = currentSearchParams();

  if (params.text.isEmpty() && !params.year && !params.season && !params.type && !params.status) {
    return;
  }

  services::search(params);
}

}  // namespace gui
