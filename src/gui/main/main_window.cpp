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

#include "main_window.hpp"

#include <QDesktopServices>
#include <QFileDialog>
#include <QMessageBox>
#include <QNetworkReply>
#include <QShortcut>
#include <QtWidgets>
#include <algorithm>
#include <optional>

#include "base/string.hpp"
#include "gui/common/spinner_widget.hpp"
#include "gui/history/history_widget.hpp"
#include "gui/library/library_widget.hpp"
#include "gui/list/list_widget.hpp"
#include "gui/main/about_dialog.hpp"
#include "gui/main/navigation_controller.hpp"
#include "gui/main/navigation_widget.hpp"
#include "gui/main/now_playing_page.hpp"
#include "gui/main/now_playing_widget.hpp"
#include "gui/main/status_bar.hpp"
#include "gui/main/status_bar_controller.hpp"
#include "gui/profile/profile_widget.hpp"
#include "gui/search/search_widget.hpp"
#include "gui/seasons/seasons_widget.hpp"
#include "gui/settings/settings_dialog.hpp"
#include "gui/statistics/statistics_widget.hpp"
#include "gui/torrents/torrents_widget.hpp"
#include "gui/utils/format.hpp"
#include "gui/utils/page_zoom.hpp"
#include "gui/utils/theme.hpp"
#include "gui/utils/tray_icon.hpp"
#include "gui/utils/widgets.hpp"
#include "link/discord.hpp"
#include "link/http.hpp"
#ifdef Q_OS_LINUX
#include "link/irc.hpp"
#endif
#include "akyuu/accounts.hpp"
#include "akyuu/application.hpp"
#include "akyuu/config.h"
#include "akyuu/network.hpp"
#include "akyuu/script.hpp"
#include "akyuu/session.hpp"
#include "akyuu/settings.hpp"
#include "akyuu/update_service.hpp"
#include "akyuu/version.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_export.hpp"
#include "media/anime_utils.hpp"
#include "sync/anilist/anilist.hpp"
#include "sync/kitsu/kitsu.hpp"
#include "sync/myanimelist/myanimelist.hpp"
#include "sync/queue.hpp"
#include "sync/service.hpp"
#include "track/episode.hpp"
#include "track/feed_aggregator.hpp"
#include "track/library.hpp"
#include "track/media.hpp"
#include "track/play.hpp"
#include "track/recognition_relations.hpp"
#include "track/update_session.hpp"
#include "ui_main_window.h"

#ifdef Q_OS_WINDOWS
#include "gui/platforms/windows.hpp"
#endif

namespace gui {

MainWindow::MainWindow() : QMainWindow(), ui_(new Ui::MainWindow) {
  ui_->setupUi(this);

  // The menu bar is always shown, so the button that stands in for it is not needed
  ui_->actionMenu->setVisible(false);

#ifdef Q_OS_WINDOWS
  enableMicaBackground(this);
#endif

  if (const auto geometry = akyuu::session.mainWindowGeometry(); !geometry.isEmpty()) {
    restoreGeometry(geometry);
    centerWidgetToScreen(this);
  }

  // Do not call `init()` here, as it relies on the main window pointer being
  // available through the application instance.
}

MainWindow* mainWindow() {
  return akyuu::app()->mainWindow();
}

NavigationWidget* MainWindow::navigation() const {
  return m_navigationWidget;
}

NowPlayingWidget* MainWindow::nowPlaying() const {
  return m_nowPlayingWidget;
}

QLineEdit* MainWindow::searchBox() const {
  return m_searchBox;
}

StatusBarController* MainWindow::statusBarController() const {
  return m_statusBarController;
}

Ui::MainWindow* MainWindow::ui() const {
  return ui_;
}

void MainWindow::init() {
  initActions();
  initZoomActions();
  initShortcuts();
  initShareMenu();
  initIcons();
  initTrayIcon();
  initToolbar();
  initStatusbar();
  initNavigation();
  initNowPlaying();
  updateTitle();

  if (akyuu::settings.syncOnStartup()) synchronize();
  // Newer anime relations come with the update check
  if (akyuu::settings.appCheckForUpdates()) {
    checkForUpdates(true);
    track::recognition::updateRelations();
  }
}

void MainWindow::initShortcuts() {
  // These work wherever the focus is in the window
  const auto focusSearch = [this]() {
    if (!m_searchBox) return;
    m_searchBox->setFocus(Qt::ShortcutFocusReason);
    m_searchBox->selectAll();
  };
  for (const auto& key : {QKeySequence{QKeySequence::Find}, QKeySequence{Qt::Key_F3}}) {
    connect(new QShortcut(key, this), &QShortcut::activated, this, focusSearch);
  }

  connect(new QShortcut(QKeySequence{Qt::CTRL | Qt::Key_Tab}, this), &QShortcut::activated, this,
          [this]() { m_navigationController->cycleListStatus(1); });
  connect(new QShortcut(QKeySequence{Qt::CTRL | Qt::SHIFT | Qt::Key_Backtab}, this),
          &QShortcut::activated, this, [this]() { m_navigationController->cycleListStatus(-1); });
}

void MainWindow::initShareMenu() {
  const auto menu = new QMenu(tr("Share current episode"), this);
  menu->addAction(u"Discord"_s, this, [this]() { announceCurrentEpisode(ShareChannel::Discord); });
  menu->addAction(u"HTTP"_s, this, [this]() { announceCurrentEpisode(ShareChannel::Http); });
#ifdef Q_OS_LINUX
  menu->addAction(u"IRC"_s, this, [this]() { announceCurrentEpisode(ShareChannel::Irc); });
#endif

  ui_->menuList->insertMenu(ui_->menuExport->menuAction(), menu);
  ui_->menuList->insertSeparator(ui_->menuExport->menuAction());

  // Only something recognized can be shared
  connect(ui_->menuList, &QMenu::aboutToShow, this, [menu]() {
    const auto episode = track::media::detection()->getCurrentEpisode();
    menu->setEnabled(episode && episode->animeId() != anime::kUnknownId);
  });
}

// Ctrl and Shift, because Ctrl alone with +, - and the digits edits the list.
//
// Qt matches a shortcut both by the key as it is without Shift, with Shift among the modifiers,
// and by what Shift types on it, without Shift (`QXkbCommon::possibleKeyCombinations`). So where
// + takes Shift (US on =, Turkish on 4), Ctrl+Shift on that key arrives as Ctrl++, and where it
// does not (German), as Ctrl+Shift++. - and 0 take no Shift on these layouts. Ctrl+= must stay
// unbound: Ctrl+Shift+0 arrives as Ctrl+= on the Turkish layout.
void MainWindow::initZoomActions() {
  m_actionZoomIn = new QAction(tr("Zoom In"), this);
  m_actionZoomIn->setShortcuts(
      {QKeySequence{Qt::CTRL | Qt::SHIFT | Qt::Key_Plus}, QKeySequence{Qt::CTRL | Qt::Key_Plus}});
  m_actionZoomOut = new QAction(tr("Zoom Out"), this);
  m_actionZoomOut->setShortcut(QKeySequence{Qt::CTRL | Qt::SHIFT | Qt::Key_Minus});
  m_actionResetZoom = new QAction(tr("Reset Zoom"), this);
  m_actionResetZoom->setShortcut(QKeySequence{Qt::CTRL | Qt::SHIFT | Qt::Key_0});

  const auto route = [this](void (PageZoom::*zoom)()) {
    return [this, zoom]() {
      if (const auto pageZoom = currentPageZoom()) (pageZoom->*zoom)();
    };
  };
  connect(m_actionZoomIn, &QAction::triggered, this, route(&PageZoom::zoomIn));
  connect(m_actionZoomOut, &QAction::triggered, this, route(&PageZoom::zoomOut));
  connect(m_actionResetZoom, &QAction::triggered, this, route(&PageZoom::resetZoom));

  addActions({m_actionZoomIn, m_actionZoomOut, m_actionResetZoom});

  // Ctrl and the mouse wheel, anywhere on the page. Seen before the views, which would scroll by
  // pages or zoom on their own.
  qApp->installEventFilter(this);
}

PageZoom* MainWindow::currentPageZoom() const {
  const auto page = ui_->stackedWidget->currentWidget();
  return page ? page->findChild<PageZoom*>() : nullptr;
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
  // A choice with a check mark, pressed: the menu draws the pressed item with its radio button
  // filled, next to the mark of the current choice. Hyprland fades a closing menu out from its
  // last frame, so for a moment two choices seemed checked (seen at 240 fps, in every such menu).
  // The press never reaches the menu, and the release closes the menus before the choice is
  // checked, so the fade-out shows the frame from before the click.
  if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease) {
    if (const auto menu = qobject_cast<QMenu*>(watched)) {
      const auto mouseEvent = static_cast<QMouseEvent*>(event);
      const auto action = menu->actionAt(mouseEvent->position().toPoint());
      if (mouseEvent->button() == Qt::LeftButton && action && action->isCheckable() &&
          action->isEnabled() && !action->menu()) {
        if (event->type() == QEvent::MouseButtonRelease) {
          for (auto parent = menu; parent; parent = qobject_cast<QMenu*>(parent->parentWidget())) {
            parent->hide();
          }
          QTimer::singleShot(0, action, [action]() { action->trigger(); });
        }
        return true;
      }
    }
  }

  if (event->type() == QEvent::Wheel) {
    const auto wheelEvent = static_cast<QWheelEvent*>(event);
    const auto widget = qobject_cast<QWidget*>(watched);
    const auto page = ui_->stackedWidget->currentWidget();
    if (wheelEvent->modifiers() == Qt::ControlModifier && widget && page &&
        page->isAncestorOf(widget)) {
      if (const auto pageZoom = currentPageZoom()) {
        const auto delta = wheelEvent->angleDelta().y();
        if (delta > 0) pageZoom->zoomIn();
        if (delta < 0) pageZoom->zoomOut();
        return true;
      }
    }
  }
  return QMainWindow::eventFilter(watched, event);
}

void MainWindow::initActions() {
  ui_->actionProfile->setToolTip(tr("Profile"));
  ui_->actionSynchronize->setToolTip(
      tr("Synchronize with %1").arg(services::serviceName(services::currentServiceId())));

  connect(ui_->actionAddNewFolder, &QAction::triggered, this, &MainWindow::addNewFolder);
  connect(ui_->actionExit, &QAction::triggered, this, &QApplication::quit, Qt::QueuedConnection);
  // Saved on quit rather than on close: with close to tray, closing only hides the window, and Exit
  // from the tray menu reaches no close event at all.
  connect(qApp, &QCoreApplication::aboutToQuit, this, &MainWindow::saveSession);
  connect(ui_->actionSettings, &QAction::triggered, this, [this]() { SettingsDialog::show(this); });
  connect(ui_->actionLibraryFolders, &QAction::triggered, this,
          [this]() { SettingsDialog::show(this, SettingsPageId::Library); });
  // Both actions pick the anime themselves, so a failure has to be said out loud
  const auto playbackFailed = [this](const QString& text) {
    m_statusBarController->showMessage({
        .source = StatusBarController::Source::Playback,
        .text = text,
        .spin = false,
    });
  };
  connect(ui_->actionPlayNextEpisode, &QAction::triggered, this, [playbackFailed]() {
    if (!track::playNextEpisodeOfLastWatchedAnime()) {
      playbackFailed(tr("Could not find the next episode of the last anime you watched."));
    }
  });
  connect(ui_->actionPlayRandomAnime, &QAction::triggered, this, [playbackFailed]() {
    if (!track::playRandomAnime()) {
      playbackFailed(tr("Could not find any episode to play."));
    }
  });
  connect(ui_->actionExportListAsMarkdown, &QAction::triggered, this,
          [this]() { exportList(ExportFormat::Markdown); });
  connect(ui_->actionExportListAsMyAnimeListXML, &QAction::triggered, this,
          [this]() { exportList(ExportFormat::MyAnimeListXml); });
  connect(ui_->menuExternalLinks, &QMenu::aboutToShow, this, &MainWindow::initExternalLinksMenu);
  connect(ui_->menuServices, &QMenu::aboutToShow, this, &MainWindow::initServicesMenu);
  connect(ui_->menuView, &QMenu::aboutToShow, this, &MainWindow::initViewMenu);
  connect(ui_->actionAbout, &QAction::triggered, this, &MainWindow::about);
  connect(ui_->actionProfile, &QAction::triggered, this, &MainWindow::profile);
  connect(ui_->actionDisplayWindow, &QAction::triggered, this, &MainWindow::displayWindow);
  connect(ui_->actionSynchronize, &QAction::triggered, this, &MainWindow::synchronize);

  connect(ui_->actionScanAvailableEpisodes, &QAction::triggered, this, [this]() {
    m_statusBarController->showMessage({
        .source = StatusBarController::Source::Library,
        .text = tr("Scanning available episodes..."),
    });
    track::library()->scan();
  });
  connect(track::library(), &track::Library::scanCompleted, this,
          [this](const int animeCount, const int episodeCount) {
            m_statusBarController->showMessage({
                .source = StatusBarController::Source::Library,
                .text = tr("Found %1 episodes of %2 anime.").arg(episodeCount).arg(animeCount),
                .spin = false,
            });
          });

  ui_->actionToggleDetection->setChecked(akyuu::settings.mediaDetectionEnabled());
  connect(ui_->actionToggleDetection, &QAction::toggled, this, [](const bool checked) {
    akyuu::settings.setMediaDetectionEnabled(checked);
    track::media::detection()->setEnabled(checked);
  });
  connect(track::media::detection(), &track::media::Detection::enabledChanged, this,
          [this](const bool enabled) {
            const QSignalBlocker blocker(ui_->actionToggleDetection);
            ui_->actionToggleDetection->setChecked(enabled);
          });

  ui_->actionToggleSharing->setChecked(akyuu::settings.sharingEnabled());
  connect(ui_->actionToggleSharing, &QAction::toggled, this, [this](const bool checked) {
    akyuu::settings.setSharingEnabled(checked);
    // Turning it back on shows the current episode on Discord. HTTP and IRC are not told again,
    // since they already heard of it or will with the next one.
    if (checked) {
      refreshDiscordPresence();
    } else {
      share::discord()->clearPresence();
      shareEpisodeEnd();
    }
  });
  connect(share::discord(), &share::Discord::settingsApplied, this,
          &MainWindow::refreshDiscordPresence);

  connect(ui_->actionCheckForUpdates, &QAction::triggered, this, [this]() { checkForUpdates(); });

  ui_->actionToggleSynchronization->setChecked(akyuu::settings.syncEnabled());
  connect(ui_->actionToggleSynchronization, &QAction::toggled, this,
          [](const bool checked) { akyuu::settings.setSyncEnabled(checked); });
}

void MainWindow::initIcons() {
  ui_->menuLibraryFolders->setIcon(theme.getIcon("folder"));
  ui_->menuExport->setIcon(theme.getIcon("export_notes"));

  ui_->actionAddNewFolder->setIcon(theme.getIcon("create_new_folder"));
  ui_->actionAbout->setIcon(theme.getIcon("info"));
  ui_->actionBack->setIcon(theme.getIcon("arrow_back"));
  ui_->actionCheckForUpdates->setIcon(theme.getIcon("cloud_download"));
  ui_->actionDonate->setIcon(theme.getIcon("favorite"));
  ui_->actionExit->setIcon(theme.getIcon("logout"));
  ui_->actionForward->setIcon(theme.getIcon("arrow_forward"));
  ui_->actionLibraryFolders->setIcon(theme.getIcon("folder"));
  ui_->actionMenu->setIcon(theme.getIcon("menu"));
  ui_->actionPlayNextEpisode->setIcon(theme.getIcon("skip_next"));
  ui_->actionPlayRandomAnime->setIcon(theme.getIcon("shuffle"));
  ui_->actionProfile->setIcon(theme.getIcon("account_circle"));
  ui_->actionScanAvailableEpisodes->setIcon(theme.getIcon("pageview"));
  ui_->actionSettings->setIcon(theme.getIcon("settings"));
  ui_->actionSupport->setIcon(theme.getIcon("help"));
  ui_->actionSynchronize->setIcon(theme.getIcon("sync"));
}

void MainWindow::initNavigation() {
  m_navigationWidget = new NavigationWidget(this);
  m_navigationWidget->setVisible(akyuu::settings.sidebarVisible());
  // Connects to m_navigationWidget's signals on construction, so it must come after.
  m_navigationController = new NavigationController(this);

  const bool hasWatching = std::ranges::any_of(anime::db.entries(), [](const auto& entry) {
    return !entry.pending_delete && entry.status == anime::list::Status::Watching;
  });
  if (hasWatching) {
    navigateToListStatus(anime::list::Status::Watching);
  } else {
    navigateTo(MainWindowPage::List);
  }

  ui_->splitter->insertWidget(0, m_navigationWidget);
  // The page takes up the extra width and is the first to give it back
  ui_->splitter->setStretchFactor(0, 0);
  ui_->splitter->setStretchFactor(1, 1);
  connect(ui_->splitter, &QSplitter::splitterMoved, this,
          [this](const int pos) { m_draggedSidebarWidth = pos; });
}

void MainWindow::initNowPlaying() {
  m_nowPlayingWidget = new NowPlayingWidget(ui_->centralWidget);

  ui_->centralWidget->layout()->addWidget(m_nowPlayingWidget);
  m_nowPlayingWidget->hide();

  connect(track::media::detection(), &track::media::Detection::currentEpisodeChanged, this,
          &MainWindow::notifyEpisodeDetected);

  connect(track::media::detection(), &track::media::Detection::currentEpisodeChanged, this,
          &MainWindow::shareEpisode);
  connect(track::updateSession(), &track::UpdateSession::listUpdated, this,
          &MainWindow::shareListUpdate);

  // The anime being watched can turn out to be private when the list arrives
  connect(&anime::db, &anime::Database::entryUpdated, this, [this](const int id) {
    const auto entry = anime::db.entry(id);
    if (!entry || !entry->is_private) return;
    const auto episode = track::media::detection()->getCurrentEpisode();
    if (!episode || episode->animeId() != id) return;
    share::discord()->clearPresence();
    shareEpisodeEnd();
  });
}

// As in v1, HTTP also hears when an episode ends and when the list is updated for it
void MainWindow::shareEpisodeEnd() {
  if (!m_httpEpisode) return;

  share::http::announce(*m_httpEpisode, u"stopped"_s);
  m_httpEpisode.reset();
}

void MainWindow::shareListUpdate(const track::Episode& episode) const {
  if (!akyuu::settings.sharingEnabled()) return;
  if (const auto entry = anime::db.entry(episode.animeId()); entry && entry->is_private) return;

  share::http::announce(episode, u"updated"_s);
}

void MainWindow::shareEpisode(const std::optional<track::Episode>& episode) {
  shareEpisodeEnd();

  if (!episode) {
    share::discord()->clearPresence();
    return;
  }

  // Private entries are never shared. Whatever is on display is cleared, so the previous episode
  // does not linger there.
  const auto entry = anime::db.entry(episode->animeId());
  if ((entry && entry->is_private) || !akyuu::settings.sharingEnabled()) {
    share::discord()->clearPresence();
    return;
  }

  share::http::announce(*episode, u"playing"_s);
  m_httpEpisode = episode;

  // Only HTTP hears about episodes that are not recognized. IRC and Discord are public, and the
  // raw file name could be anything.
  if (episode->animeId() == anime::kUnknownId) {
    share::discord()->clearPresence();
    return;
  }

#ifdef Q_OS_LINUX
  share::irc::announce(*episode);
#endif
  updateDiscordPresence(*episode, false);
}

// The current episode on Discord, for when sharing or Discord is turned on while it plays
void MainWindow::refreshDiscordPresence() const {
  if (!akyuu::settings.sharingEnabled() || !akyuu::settings.discordEnabled()) return;

  const auto episode = track::media::detection()->getCurrentEpisode();
  if (!episode || episode->animeId() == anime::kUnknownId) return;

  if (const auto entry = anime::db.entry(episode->animeId()); entry && entry->is_private) return;

  updateDiscordPresence(*episode, false);
}

void MainWindow::updateDiscordPresence(const track::Episode& episode, const bool force) const {
  const auto item = anime::db.item(episode.animeId());
  const auto title = item ? QString::fromStdString(anime::preferredTitle(*item))
                          : QString::fromStdString(episode.element(anitomy::ElementKind::Title));

  // "Episode 5/12 by Group", the group being optional
  auto state = u"$if(%episode%,Episode %episode%$if(%total%,/%total%) )"_s;
  if (akyuu::settings.discordGroupEnabled()) state += u"$if(%group%,by %group%)"_s;

  share::discord()->updatePresence(title, akyuu::replaceVariables(state, episode),
                                   item ? QString::fromStdString(item->image_url) : QString{},
                                   std::time(nullptr), force);
}

// Shares on one channel on request, even when that channel or sharing as a whole is turned off.
// Private entries are still kept back.
void MainWindow::announceCurrentEpisode(const ShareChannel channel) {
  const auto episode = track::media::detection()->getCurrentEpisode();
  if (!episode || episode->animeId() == anime::kUnknownId) return;

  if (const auto entry = anime::db.entry(episode->animeId()); entry && entry->is_private) {
    m_statusBarController->showMessage({
        .source = StatusBarController::Source::Playback,
        .text = tr("This anime is private on your list, so it is not shared."),
        .spin = false,
    });
    return;
  }

  switch (channel) {
    case ShareChannel::Discord:
      updateDiscordPresence(*episode, true);
      break;
    case ShareChannel::Http:
      share::http::announceNow(*episode);
      break;
    case ShareChannel::Irc:
#ifdef Q_OS_LINUX
      share::irc::announce(*episode, true);
#endif
      break;
  }
}

// Every page keeps its own text, and the box says what it does there
void MainWindow::switchSearchText(MainWindowPage from, MainWindowPage to) {
  if (!m_searchBox) return;

  // The window starts on the page it opens with, so the first switch has no text to swap but
  // still has to set the placeholder.
  const bool isPageChange = from != to;
  if (isPageChange) m_searchTexts[from] = m_searchBox->text();

  const auto service = services::serviceName(services::currentServiceId());
  QString placeholder;
  switch (to) {
    case MainWindowPage::List:
    case MainWindowPage::Seasons:
      placeholder = tr("Filter list");
      break;
    // Pages that have nothing to filter search the service instead
    case MainWindowPage::Home:
    case MainWindowPage::History:
    case MainWindowPage::Profile:
    case MainWindowPage::Statistics:
    case MainWindowPage::Search:
      placeholder = tr("Search %1 for anime").arg(service);
      break;
    case MainWindowPage::Torrents:
      placeholder = tr("Filter torrents");
      break;
    default:
      break;
  }

  // Pages that do nothing with the text get an empty, disabled box rather than a stale one.
  m_searchBox->setEnabled(!placeholder.isEmpty());
  m_searchBox->setPlaceholderText(placeholder);
  if (placeholder.isEmpty()) {
    m_searchBox->clear();
  } else if (isPageChange) {
    m_searchBox->setText(m_searchTexts[to]);
  }
}

void MainWindow::initPage(MainWindowPage page) {
  static QSet<MainWindowPage> initializedPages;

  if (initializedPages.contains(page)) return;

  // Every page zooms on its own; `name` keeps its level in the settings
  static const auto init_page = [](QWidget* page, QWidget* widget, const QString& name) {
    const auto layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(widget);
    new PageZoom(widget, name);
  };

  switch (page) {
    case MainWindowPage::Home:
      init_page(ui_->homePage, new NowPlayingPage(ui_->homePage), u"nowPlaying"_s);
      break;

    case MainWindowPage::Search:
      m_searchWidget = new SearchWidget(ui_->searchPage);
      init_page(ui_->searchPage, m_searchWidget, u"search"_s);
      break;

    case MainWindowPage::List:
      m_listWidget = new ListWidget(ui_->listPage);
      init_page(ui_->listPage, m_listWidget, u"list"_s);
      break;

    case MainWindowPage::History:
      m_historyWidget = new HistoryWidget(ui_->historyPage);
      init_page(ui_->historyPage, m_historyWidget, u"history"_s);
      break;

    case MainWindowPage::Library:
      m_libraryWidget = new LibraryWidget(ui_->libraryPage);
      init_page(ui_->libraryPage, m_libraryWidget, u"library"_s);
      break;

    case MainWindowPage::Seasons:
      m_seasonsWidget = new SeasonsWidget(ui_->seasonsPage);
      init_page(ui_->seasonsPage, m_seasonsWidget, u"seasons"_s);
      break;

    case MainWindowPage::Torrents:
      m_torrentsWidget = new TorrentsWidget(ui_->torrentsPage);
      init_page(ui_->torrentsPage, m_torrentsWidget, u"torrents"_s);
      break;

    case MainWindowPage::Profile:
      m_profileWidget = new ProfileWidget(ui_->profilePage);
      init_page(ui_->profilePage, m_profileWidget, u"profile"_s);
      break;

    case MainWindowPage::Statistics:
      m_statisticsWidget = new StatisticsWidget(ui_->statisticsPage);
      init_page(ui_->statisticsPage, m_statisticsWidget, u"statistics"_s);
      break;
  }

  initializedPages.insert(page);
}

void MainWindow::initStatusbar() {
  const auto statusbar = new StatusBar(this);
  statusbar->setObjectName(ui_->statusbar->objectName());
  setStatusBar(statusbar);
  ui_->statusbar = statusbar;

  const auto spinner = new SpinnerWidget(this);
  const auto spinnerContainer = new QWidget(this);
  const auto spinnerLayout = new QVBoxLayout(spinnerContainer);
  spinnerLayout->setContentsMargins(0, 2, 0, 0);
  spinnerLayout->addWidget(spinner);
  ui_->statusbar->addPermanentWidget(spinnerContainer);

  m_statusBarController = new StatusBarController(this, statusbar, spinner);

  const QList<services::Service*> services{
      services::anilist::Service::instance(),
      services::kitsu::Service::instance(),
      services::myanimelist::Service::instance(),
  };
  for (auto* service : services) {
    connect(service, &services::Service::authenticationCompleted, this,
            [this](const bool authenticated) {
              if (!authenticated) return;

              const auto sender_service = qobject_cast<services::Service*>(sender());
              const auto slug = services::serviceSlug(sender_service->id()).toStdString();
              const auto username = akyuu::accounts.serviceUsername(slug);

              m_statusBarController->showMessage({
                  .source = StatusBarController::Source::Sync,
                  .text = tr("Logged in as %1.").arg(username),
                  .spin = false,
              });
            });
    connect(service, &services::Service::listEntriesFetched, this, [this]() {
      m_statusBarController->clearMessage(StatusBarController::Source::Sync);
      setEnabled(true);
    });
    connect(service, &services::Service::errorOccurred, this, [this](const QString& message) {
      const auto sender_service = qobject_cast<services::Service*>(sender());
      m_statusBarController->showMessage({
          .source = StatusBarController::Source::Sync,
          .text = services::tagMessage(sender_service->id(), message),
          .spin = false,
      });
      setEnabled(true);
    });
    connect(service, &services::Service::transferProgress, this,
            [this](const qint64 current, const qint64 total) {
              m_statusBarController->showMessage({
                  .source = StatusBarController::Source::Sync,
                  .text = tr("Synchronizing with %1... (%2)")
                              .arg(services::serviceName(services::currentServiceId()))
                              .arg(gui::formatTransferProgress(current, total)),
              });
            });
  }

  connect(&services::queue, &services::Queue::changed, this, [this]() {
    if (services::queue.count() == 0) {
      m_statusBarController->clearMessage(StatusBarController::Source::Sync);
      setEnabled(true);
    }
  });

  connect(&services::queue, &services::Queue::processing, this, [this](const int animeId) {
    const auto item = anime::db.item(animeId);
    const auto entry = anime::db.entry(animeId);
    if (!item || !entry) return;

    const auto title = anime::preferredTitle(*item);

    QString text;
    if (entry->pending_delete) {
      text = tr("Deleting list entry... (%1)").arg(title);
    } else if (entry->id == anime::list::kUnknownId) {
      text = tr("Adding to list... (%1)").arg(title);
    } else {
      text = tr("Updating list entry... (%1)").arg(title);
    }

    m_statusBarController->showMessage({
        .source = StatusBarController::Source::Sync,
        .text = text,
    });
  });

  connect(&services::queue, &services::Queue::queuedWhileUnauthenticated, this,
          [this](const int animeId) {
            const auto item = anime::db.item(animeId);
            if (!item) return;

            m_statusBarController->showMessage({
                .source = StatusBarController::Source::Sync,
                .text = tr("%1 is queued for update.").arg(anime::preferredTitle(*item)),
                .spin = false,
            });
          });

  connect(&anime::db, &anime::Database::itemDeleted, this, [this](const int, const QString& title) {
    if (title.isEmpty()) return;

    m_statusBarController->showMessage({
        .source = StatusBarController::Source::Sync,
        .text = tr("Anime removed from database: %1").arg(title),
        .spin = false,
    });
  });
}

// A save dialog rather than a folder picker, so the file name can be changed
void MainWindow::exportList(const ExportFormat format) {
  const bool markdown = format == ExportFormat::Markdown;

  const auto name = u"animelist_%1.%2"_s.arg(QDateTime::currentSecsSinceEpoch())
                        .arg(markdown ? u"md"_s : u"xml"_s);
  const auto filter = markdown ? tr("Markdown (*.md)") : tr("MyAnimeList XML (*.xml)");

  const auto path = QFileDialog::getSaveFileName(this, tr("Select Export Location"),
                                                 u"%1/%2"_s.arg(QDir::homePath(), name), filter);

  if (path.isEmpty()) return;

  const auto report = [this](const QString& text, const bool spin = false) {
    m_statusBarController->showMessage({
        .source = StatusBarController::Source::Export,
        .text = text,
        .spin = spin,
    });
  };

  if (markdown) {
    report(anime::list::exportAsMarkdown(path.toStdString())
               ? tr("Exported list to: %1").arg(path)
               : tr("Could not export list to: %1").arg(path));
    return;
  }

  const auto service = services::currentServiceId();

  // An AniList list knows its MyAnimeList IDs only by asking AniList, so they are looked up first.
  if (service == services::ServiceId::AniList) {
    report(tr("Looking up MyAnimeList IDs..."), true);
    const auto ids = anime::db.entries() |
                     std::views::transform([](const auto& entry) { return entry.anime_id; }) |
                     std::ranges::to<QList>();
    services::anilist::Service::instance()->fetchMalIds(
        ids, [report, path](const std::optional<QMap<int, int>>& malIds) {
          if (!malIds) {
            report(tr("Could not look up MyAnimeList IDs, so the list was not exported."));
            return;
          }
          int skipped = 0;
          if (!anime::list::exportAsXml(path.toStdString(), &*malIds, &skipped)) {
            report(tr("Could not export list to: %1").arg(path));
            return;
          }
          auto text = tr("Exported list to: %1").arg(path);
          if (skipped > 0) {
            text += u" "_s + tr("(%1 anime left out, MyAnimeList does not have them)").arg(skipped);
          }
          report(text);
        });
    return;
  }

  const auto exported = anime::list::exportAsXml(path.toStdString());

  auto text = exported ? tr("Exported list to: %1").arg(path)
                       : tr("Could not export list to: %1").arg(path);

  // Kitsu's IDs would end up in a MyAnimeList field. Saying so beats handing over a file that looks
  // importable.
  if (exported && service != services::ServiceId::MyAnimeList) {
    text +=
        u" "_s + tr("(anime IDs are %1's, not MyAnimeList's)").arg(services::serviceName(service));
  }

  report(text);
}

void MainWindow::checkForUpdates(bool silent) {
  if (m_updateService) return;
  const auto service = new akyuu::UpdateService{akyuu::network(), this};
  m_updateService = service;
  if (!silent) {
    m_statusBarController->showMessage({
        .source = StatusBarController::Source::Sync,
        .text = tr("Checking for updates..."),
    });
  }
  connect(service, &akyuu::UpdateService::failed, this,
          [this, service, silent](const QString& error) {
            m_updateService.clear();
            service->deleteLater();
            if (silent) return;
            m_statusBarController->clearMessage(StatusBarController::Source::Sync);
            QMessageBox::warning(this, tr("Check for Updates"),
                                 tr("Could not check for updates: %1").arg(error));
          });
  connect(service, &akyuu::UpdateService::checked, this,
          [this, service, silent](const akyuu::ReleaseSelection& selected) {
            m_updateService.clear();
            service->deleteLater();
            if (!silent) m_statusBarController->clearMessage(StatusBarController::Source::Sync);
            using Status = akyuu::ReleaseSelection::Status;
            if (selected.status == Status::NoReleases ||
                selected.status == Status::NoCompatibleRelease ||
                selected.status == Status::InvalidResponse) {
              if (!silent)
                QMessageBox::information(this, tr("Check for Updates"),
                                         tr("No compatible releases are available yet."));
              return;
            }
            const bool upToDate = selected.status == Status::UpToDate;
            if (upToDate && silent) return;
            const auto version = QString::fromStdString(akyuu::version().to_string());
            auto message = upToDate ? tr("You are up to date (%1).").arg(version)
                                    : tr("Akyuu %1 is available. Installed version: %2.")
                                          .arg(QString::fromStdString(selected.version.to_string()))
                                          .arg(version);
            const auto target = akyuu::updateTarget();
            const auto instructions = akyuu::updateInstructions(target);
            if (!instructions.isEmpty()) message += u"\n\n"_s + instructions;
            const auto package = akyuu::selectPackage(selected.assets, target);
            QMessageBox dialog{QMessageBox::Information, tr("Check for Updates"), message,
                               QMessageBox::Close, this};
            const auto download =
                package ? dialog.addButton(tr("Download"), QMessageBox::AcceptRole) : nullptr;
            const auto downloads = dialog.addButton(tr("All downloads"), QMessageBox::ActionRole);
            const auto guide = dialog.addButton(tr("Installation guide"), QMessageBox::ActionRole);
            dialog.setDefaultButton(QMessageBox::Close);
            dialog.exec();
            if (download && dialog.clickedButton() == download) {
              downloadUpdate(*package, selected.tag);
            } else if (dialog.clickedButton() == downloads) {
              QDesktopServices::openUrl(QUrl{selected.page});
            } else if (dialog.clickedButton() == guide) {
              QDesktopServices::openUrl(QUrl{
                  u"https://github.com/ligneo/akyuu/wiki/How-to-Compile#installing-a-release"_s});
            }
          });
  service->check(akyuu::version());
}

void MainWindow::downloadUpdate(const akyuu::ReleaseAsset& asset, const QString& tag) {
  const auto destination = QFileDialog::getSaveFileName(
      this, tr("Download update"),
      QDir{QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)}.filePath(
          asset.name));
  if (destination.isEmpty() || m_updateService) return;
  const auto service = new akyuu::UpdateService{akyuu::network(), this};
  m_updateService = service;
  const auto progress =
      new QProgressDialog{tr("Downloading %1...").arg(asset.name), tr("Cancel"), 0, 100, this};
  progress->setAutoClose(false);
  progress->setAutoReset(false);
  progress->setMinimumDuration(0);
  const auto finish = [this, service, progress]() {
    m_updateService.clear();
    progress->hide();
    progress->deleteLater();
    service->deleteLater();
  };
  connect(progress, &QProgressDialog::canceled, service, &akyuu::UpdateService::cancel);
  connect(service, &akyuu::UpdateService::progress, progress,
          [progress](qint64 received, qint64 total) {
            progress->setValue(static_cast<int>(received * 100 / total));
          });
  connect(service, &akyuu::UpdateService::cancelled, this, finish);
  connect(service, &akyuu::UpdateService::failed, this, [this, finish](const QString& error) {
    finish();
    QMessageBox::warning(this, tr("Download update"),
                         tr("Could not download the update: %1").arg(error));
  });
  connect(service, &akyuu::UpdateService::downloaded, this, [this, finish](const QString& path) {
    finish();
    QMessageBox dialog{QMessageBox::Information, tr("Download complete"),
                       tr("The verified download was saved to %1.").arg(path), QMessageBox::Close,
                       this};
    const auto folder = dialog.addButton(tr("Open folder"), QMessageBox::ActionRole);
    dialog.exec();
    if (dialog.clickedButton() == folder) {
      QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo{path}.absolutePath()));
    }
  });
  service->download(asset, tag, destination);
}

// Built from a setting, one `Name|URL` per line, with "-" for a separator
void MainWindow::initExternalLinksMenu() {
  ui_->menuExternalLinks->clear();

  for (const auto& link : akyuu::settings.externalLinks()) {
    const auto text = QString::fromStdString(link);

    if (text.trimmed() == u"-"_s) {
      ui_->menuExternalLinks->addSeparator();
      continue;
    }

    const auto parts = text.split(u'|');
    if (parts.size() < 2) continue;

    const auto url = parts.at(1);
    ui_->menuExternalLinks->addAction(parts.at(0), this,
                                      [url]() { QDesktopServices::openUrl(QUrl{url}); });
  }
}

// Only the service being used has user pages worth listing
void MainWindow::initServicesMenu() {
  // Synchronize already lives in the List menu, so this one only carries the user pages.
  ui_->menuServices->clear();

  const auto addLink = [this](const QString& text, const QString& url) {
    ui_->menuServices->addAction(text, this, [url]() { QDesktopServices::openUrl(QUrl{url}); });
  };

  const auto service = services::currentServiceId();

  switch (service) {
    case services::ServiceId::AniList: {
      const auto user = QString::fromStdString(akyuu::accounts.anilistUsername());
      if (user.isEmpty()) break;
      addLink(tr("Go to my profile"), u"https://anilist.co/user/%1"_s.arg(user));
      addLink(tr("Go to my stats"), u"https://anilist.co/user/%1/stats"_s.arg(user));
      break;
    }
    case services::ServiceId::Kitsu: {
      const auto user = QString::fromStdString(akyuu::accounts.kitsuUsername());
      if (user.isEmpty()) break;
      addLink(tr("Go to my feed"), u"https://kitsu.app"_s);
      addLink(tr("Go to my library"), u"https://kitsu.app/users/%1/library"_s.arg(user));
      addLink(tr("Go to my profile"), u"https://kitsu.app/users/%1"_s.arg(user));
      break;
    }
    case services::ServiceId::MyAnimeList: {
      const auto user = QString::fromStdString(akyuu::accounts.myanimelistUsername());
      if (user.isEmpty()) break;
      addLink(tr("Go to my panel"), u"https://myanimelist.net/panel.php"_s);
      addLink(tr("Go to my profile"), u"https://myanimelist.net/profile/%1"_s.arg(user));
      addLink(tr("Go to my history"), u"https://myanimelist.net/history/%1"_s.arg(user));
      break;
    }
    default:
      break;
  }
}

// The sidebar does the same job, but the menu is where the keyboard reaches it
void MainWindow::initViewMenu() {
  ui_->menuView->clear();

  // Named as in the sidebar, in the same order
  static const QList<QPair<QString, MainWindowPage>> pages{
      {tr("Now Playing"), MainWindowPage::Home},  {tr("Anime List"), MainWindowPage::List},
      {tr("History"), MainWindowPage::History},   {tr("Statistics"), MainWindowPage::Statistics},
      {tr("Search"), MainWindowPage::Search},     {tr("Seasons"), MainWindowPage::Seasons},
      {tr("Torrents"), MainWindowPage::Torrents}, {tr("Library"), MainWindowPage::Library},
  };

  for (const auto& [text, page] : pages) {
    ui_->menuView->addAction(text, this, [this, page]() { navigateTo(page); });
  }

  ui_->menuView->addSeparator();
  ui_->menuView->addAction(ui_->actionBack);
  ui_->menuView->addAction(ui_->actionForward);
  ui_->menuView->addSeparator();

  // Listed while the page can zoom. They stay enabled, so that their shortcuts keep working.
  if (currentPageZoom()) {
    ui_->menuView->addActions({m_actionZoomIn, m_actionZoomOut, m_actionResetZoom});
    ui_->menuView->addSeparator();
  }

  const auto action = ui_->menuView->addAction(tr("Show sidebar"), this, [this](bool checked) {
    m_navigationWidget->setVisible(checked);
    akyuu::settings.setSidebarVisible(checked);
  });
  action->setCheckable(true);
  action->setChecked(m_navigationWidget->isVisible());
}

// Qt has no separate minimize event, so the state change is what tells us
void MainWindow::changeEvent(QEvent* event) {
  if (event->type() == QEvent::WindowStateChange && isMinimized()) {
    if (akyuu::settings.appMinimizeToTray() && m_trayIcon && m_trayIcon->isVisible()) {
      QTimer::singleShot(0, this, &QWidget::hide);
    }
  }

  QMainWindow::changeEvent(event);
}

void MainWindow::initToolbar() {
  ui_->toolbar->setIconSize(QSize{24, 24});

  // Menu
  {
    const auto button = static_cast<QToolButton*>(ui_->toolbar->widgetForAction(ui_->actionMenu));
    button->setPopupMode(QToolButton::InstantPopup);
    // The menu bar is hidden, so this button is the only way to reach it. It used to carry a few
    // of its entries, which left the rest of them unreachable.
    button->setMenu([this]() {
      auto menu = new QMenu(this);
      menu->addMenu(ui_->menuList);
      menu->addMenu(ui_->menuLibrary);
      menu->addMenu(ui_->menuServices);
      menu->addMenu(ui_->menuView);
      menu->addMenu(ui_->menuTools);
      menu->addSeparator();
      menu->addMenu(ui_->menuHelp);
      menu->addSeparator();
      menu->addAction(ui_->actionExit);
      return menu;
    }());
  }

  // Search box
  {
    m_searchBox = new QLineEdit();
    m_searchBox->setClearButtonEnabled(true);
    // It gives way to the buttons in a narrow window, which now share the row with the menus
    m_searchBox->setMinimumWidth(120);
    m_searchBox->setMaximumWidth(320);
    m_searchBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_searchBox->setPlaceholderText(tr("Search"));

    // The search page runs the search itself; the other pages that search the service hand the
    // text over to it.
    connect(m_searchBox, &QLineEdit::returnPressed, this, [this]() {
      const auto page = static_cast<MainWindowPage>(ui_->stackedWidget->currentIndex());
      if (page != MainWindowPage::Home && page != MainWindowPage::History &&
          page != MainWindowPage::Profile && page != MainWindowPage::Statistics) {
        return;
      }
      const auto text = m_searchBox->text();
      if (!text.trimmed().isEmpty()) searchFor(text);
    });

    // As in v1. Deleted as if typed, which `clear` is not, so that a search waiting for a pause in
    // typing is called off and undo brings the text back.
    connect(new QShortcut(Qt::Key_Escape, m_searchBox, nullptr, nullptr, Qt::WidgetShortcut),
            &QShortcut::activated, m_searchBox, [this]() {
              m_searchBox->selectAll();
              m_searchBox->del();
            });

    const auto before = ui_->actionSettings;
    const auto insertSpacer = [this](QAction* before) {
      ui_->toolbar->insertWidget(before, [this]() {
        auto spacer = new QWidget(this);
        spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        return spacer;
      }());
    };

    insertSpacer(before);
    ui_->toolbar->insertWidget(before, m_searchBox);
  }

  // The menus share the toolbar's row, which held little more than the synchronize button on its
  // own below them. That button joins the others at the right.
  {
    // A menu bar keeps to the top of its space, so it is centered next to the taller buttons
    auto container = new QWidget(ui_->toolbar);
    auto layout = new QVBoxLayout(container);
    layout->setContentsMargins({});
    auto menuBar = new QMenuBar(container);
    menuBar->addActions(ui_->menubar->actions());
    layout->addWidget(menuBar, 0, Qt::AlignVCenter);
    ui_->menubar->hide();
    ui_->toolbar->insertWidget(ui_->toolbar->actions().constFirst(), container);

    ui_->toolbar->removeAction(ui_->actionSynchronize);
    ui_->toolbar->insertAction(ui_->actionSettings, ui_->actionSynchronize);
  }
}

void MainWindow::initTrayIcon() {
  auto menu = new QMenu(this);
  menu->addAction(ui_->actionDisplayWindow);
  menu->setDefaultAction(ui_->actionDisplayWindow);
  menu->addSeparator();
  // The same folders, service pages and links as the main menu
  menu->addMenu(ui_->menuLibraryFolders);
  menu->addMenu(ui_->menuServices);
  menu->addMenu(ui_->menuExternalLinks);
  menu->addSeparator();
  menu->addAction(ui_->actionSettings);
  menu->addSeparator();
  menu->addAction(ui_->actionExit);

  m_trayIcon = new TrayIcon(this, menu);
  m_trayIcon->setSleeping(!akyuu::settings.mediaDetectionEnabled());

  connect(track::media::detection(), &track::media::Detection::enabledChanged, this,
          [this](const bool enabled) { m_trayIcon->setSleeping(!enabled); });

  connect(track::aggregator(), &track::Aggregator::newEpisodesFound, this,
          [this](const QStringList& lines) {
            m_trayIcon->showMessage(tr("New torrents available"), lines.join(u'\n'));
          });

  connect(m_trayIcon, &TrayIcon::activated, this, &MainWindow::displayWindow);
  connect(m_trayIcon, &TrayIcon::messageClicked, this, &MainWindow::displayWindow);

  connect(track::updateSession(), &track::UpdateSession::confirmationRequested, this,
          [this](const track::UpdateState& state) {
            if (isActiveWindow()) return;

            const auto episode = track::media::detection()->getCurrentEpisode();
            const auto item = episode ? anime::db.item(episode->animeId()) : nullptr;
            if (!item) return;

            const auto title = QString::fromStdString(anime::preferredTitle(*item));

            if (state.reason == track::UpdateDecision::Reason::SkipsAhead) {
              m_trayIcon->showMessage(tr("Confirm list update"),
                                      tr("%1: episode %2 is ahead of your progress (%3).")
                                          .arg(title)
                                          .arg(state.episode)
                                          .arg(state.previousEpisode));
            } else {
              m_trayIcon->showMessage(tr("Do you want to update your anime list?"),
                                      u"%1\n%2"_s.arg(title, tr("Episode %1").arg(state.episode)));
            }
          });

  connect(track::media::detection(), &track::media::Detection::currentEpisodeChanged, this,
          [this](std::optional<track::Episode> episode) {
            if (!episode) {
              m_trayIcon->setBadge(TrayIcon::Badge::None);
            } else {
              const bool recognized = anime::db.item(episode->animeId()) != nullptr;
              m_trayIcon->setBadge(recognized ? TrayIcon::Badge::Success : TrayIcon::Badge::Error);
            }
          });
}

void MainWindow::closeEvent(QCloseEvent* event) {
  // The window goes away but Akyuu keeps detecting
  if (akyuu::settings.appCloseToTray() && m_trayIcon && m_trayIcon->isVisible()) {
    hide();
    event->ignore();
    return;
  }

  event->accept();
}

void MainWindow::saveSession() {
  akyuu::session.setMainWindowGeometry(saveGeometry());
  // Only a width the sidebar was dragged to; a narrow window squeezing it later is not a choice
  if (m_draggedSidebarWidth > 0) akyuu::session.setSidebarWidth(m_draggedSidebarWidth);
  if (m_listWidget) m_listWidget->saveState();
  if (m_searchWidget) m_searchWidget->saveState();
  if (m_seasonsWidget) m_seasonsWidget->saveState();
}

void MainWindow::addNewFolder() {
  constexpr auto options =
      QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks | QFileDialog::ReadOnly;

  const auto directory = QFileDialog::getExistingDirectory(this, tr("Add New Folder"), "", options);

  if (!directory.isEmpty()) {
    QMessageBox::information(this, "New Folder", directory);
  }
}

// Setting the text alone only filters what the search page already has, which can be nothing
void MainWindow::searchFor(const QString& text) {
  navigateTo(MainWindowPage::Search);
  m_searchBox->setText(text);
  emit m_searchBox->returnPressed();
}

void MainWindow::navigateTo(MainWindowPage page) {
  m_navigationController->navigateTo(page);
}

void MainWindow::navigateToListStatus(anime::list::Status status) {
  m_navigationController->navigateToListStatus(status);
}

// Qt appends the application display name to a title that does not already end with it, which
// would turn "Akyuu [debug]" into "Akyuu [debug] — Akyuu". So the marker goes in front.
void MainWindow::updateTitle() {
  auto title = u"Akyuu"_s;

  if (akyuu::app()->isDebug()) {
    title.prepend(u"[debug] "_s);
  }

  setWindowTitle(title);
}

void MainWindow::displayWindow() {
  // The window may not be shown at all: started in the tray, or closed to it
  show();
  setWindowState((windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
  raise();
  activateWindow();
}

void MainWindow::about() {
  displayAboutDialog(this);
}

void MainWindow::notifyEpisodeDetected(std::optional<track::Episode> episode) {
  if (!episode || !m_trayIcon) return;

  const auto item = anime::db.item(episode->animeId());

  if (item ? akyuu::settings.syncGoToNowPlayingRecognized()
           : akyuu::settings.syncGoToNowPlayingNotRecognized()) {
    navigateTo(MainWindowPage::Home);
  }

  if (item) {
    if (!akyuu::settings.syncNotifyRecognized()) return;

    m_trayIcon->showMessage(
        tr("Episode recognized"),
        akyuu::replaceVariables(QString::fromStdString(akyuu::settings.syncNotifyFormat()),
                                *episode));
  } else {
    if (!akyuu::settings.syncNotifyNotRecognized()) return;

    // A title can come out empty, which sent a notification with nothing in it
    auto title = QString::fromStdString(episode->element(anitomy::ElementKind::Title));
    if (title.isEmpty()) title = tr("Akyuu could not read a title from this media.");
    m_trayIcon->showMessage(tr("Episode not recognized"), title);
  }
}

void MainWindow::synchronize() {
  setEnabled(false);

  const auto serviceName = services::serviceName(services::currentServiceId());
  const auto text = services::willAuthenticate() ? tr("Authenticating with %1...").arg(serviceName)
                                                 : tr("Synchronizing with %1...").arg(serviceName);

  m_statusBarController->showMessage({
      .source = StatusBarController::Source::Sync,
      .text = text,
  });

  if (!services::synchronize()) {
    m_statusBarController->clearMessage(StatusBarController::Source::Sync);
    setEnabled(true);
  }
}

void MainWindow::profile() {
  navigateTo(MainWindowPage::Profile);
}

}  // namespace gui
