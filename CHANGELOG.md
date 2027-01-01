# Changelog

## Unreleased

Happy new year!

- There are - and + buttons for the watched episodes at the two ends of the progress bar, as in v1.
  They show on the anime under the pointer or the selected one, in the list and on the cards (#18).
- The anime list is kept whole on this computer with a MyAnimeList account. Only one anime of it was,
  and the others were gone at the next start without a connection (#19). Synchronize once after the
  update to save the list again. With the other services the same could happen to an anime that was
  added while offline.
- Importing from Taiga v1 with a MyAnimeList or Kitsu account reads the IDs of that service. An anime
  that v1 knew on more than one service could come in with the ID of another one, so that the wrong
  anime was in the list. A change that waited in the queue of v1 keeps the time it was made at.
  The password of a Kitsu account is imported as it is. It came in encoded, and could not sign in.
  Whether sharing, Discord and synchronization were on in v1 is imported too.
- Another Kitsu account that is entered while a different service is active is used when Kitsu is
  selected. The previous account was used until then.
- The Library page follows the library folders when they are changed in the settings. It showed the
  old ones until Akyuu was restarted.
- The anime list and History are sorted again when the title language is changed.
- The arrow of the sorted column no longer covers the end of its name.
- On AniList, adult anime that are not tagged Hentai count as adult in Search and Seasons too.
- Play random episode works for a completed anime whose episode count is not known.
- Akyuu installs AppStream metadata, so software centers such as GNOME Software and Discover show
  its description, links and releases.
- Ctrl and + on the numeric keypad adds an episode in the anime list, as in v1. It zoomed the page
  instead.
- Esc clears the search box, as in v1.
- Enter opens the details of the selected anime in History, as in v1.
- The log says when the settings could not be saved, as it did for the accounts.
- An episode plays after its file was moved within the library, and so do films without a number and
  sequels that are numbered on from the first season. Now Playing says when there is no such file.
  Nothing happened in these cases until the next scan.
- The folder that is made for an anime on download no longer ends with a period, as for `Bakuman.`.
  Windows drops it, so the folder was not found again.
- The episodes in a folder that was set for one anime outside the library folders are still known
  after all folders are scanned.
- `man akyuu` describes the command line options and where the data is kept.
- A later part of a series is recognized as its own entry. `Shingeki no Kyojin S3 P2 - 03` was
  counted for the first part of the season, and so were names with `Part 2`. `2nd Cour` and `Cour 2`
  are read the same way.
- A special such as `Hyouka - S00E01` is no longer counted as an episode of the series itself.
- More release names are read right: `Ranma 1-2 2024 S03E12` was taken for episodes 1 to 12, and
  `S06E32 [Episode 83]` for episodes 32 to 83. The title keeps its number in `Memories Off 3.5 - 04`.
- Anime whose titles are nearly the same are told apart by the year and the punctuation, as in v1.
  `Hunter x Hunter (2011) - 05` was counted for the series of 1999, `K-ON! - 05` for the second
  season, and `One Piece - 1100` for the remake that has not started yet. When nothing tells two of
  them apart, neither is taken, and the right one can be chosen by hand.
- Episodes that are numbered on from the first season are counted for the sequel when the episode
  count of the first one is not known as well.
- Releases of a whole season such as `[Group] Gin no Saji 2 [BD]` are no longer taken for the second
  episode of the first season.
- More titles are found: ones with a part, a name after a dash or a technical word in them, such as
  `Kizumonogatari Part 1 - Tekketsu-hen`, and ones that start with a bracket or a number, such as
  `[Oshi no Ko] - 01`.
- A special, OVA or film of the first season is recognized by its type: `Title Special.mkv` finds
  the special listed as `Title (TV Special)` on MyAnimeList, or as plain `Title` on AniList (#17).
  `Title - 01 (OVA)` is no longer counted as the first episode of the series.
- Search for this title in Now Playing, and Search in the menu of an anime, search the service. They
  only filtered what the search page already had, which said that no items were found (#17).
- Search finds a title that is written with other punctuation, such as the full-width colon that
  file names have on Windows, and a title that ends with a type the service leaves out (#17).
- On MyAnimeList, a search for a title longer than 64 characters finds it. The service turned it
  down, and the page said that no items were found (#17).
- An episode without a number or group, such as a special or a film, is sent to Discord without an
  empty line (#17).
- A half episode such as `S01E11.5` or `Episode 11.5` is no longer counted as episode 11.
- A file or torrent name with a closing bracket that has no opening one, such as
  `[Group] Title] - 05`, no longer crashes Akyuu.
- A song that is playing in a media player is no longer taken for an episode on Windows, when its name
  is close to that of an anime.
- Recent versions of Firefox are detected again on Windows, and so are Waterfox and Zen Browser in
  private browsing.
- On Windows, an episode in a browser keeps playing for Akyuu while another tab is selected, as in
  v1. It was taken for closed, and the list was not updated.
- An anime that was removed from the list is left out of the exported list, the statistics and the
  profile right away. It stayed in them until the service had removed it too.
- The Markdown export uses the title language of the settings.
- Notes of a MyAnimeList entry show `&` and quotes as they were written. They came as `&amp;` and
  `&quot;`, and editing them saved it that way.
- The synopsis keeps its paragraphs with MyAnimeList and Kitsu, and the cards show its special
  characters.
- Synchronizing with Kitsu no longer removes the genres, producers and synopsis of the anime in the
  list. The genres of search results and seasons are there as well.
- Signing in to Kitsu works with only the e-mail address and the password, as after an import from
  v1, and a new account no longer uses the token of the previous one.
- An anime with a title of one character, such as K, shows in Discord, without that title. Discord
  turned the whole activity down.
- HTTP sharing also tells when an episode has ended and when the list was updated for it, as in v1,
  with `stopped` and `updated` as the `%playstatus%`. It only heard of the start.
- An anime that is made private while it plays is cleared from Discord.
- A start or completion date of which only the year or the month is known is no longer shown as if it
  was missing.

## 0.7.0

- The progress bar of a series whose episode count is not known yet shows the aired episodes and
  the ones in library folders too, by RadCraftplay (#16). They are drawn to the same scale as the
  watched part, and a long series such as One Piece shows how far behind you are, as in v1.
- An airing series with a known episode count is no longer drawn as fully aired after its 13th
  week, and one that has not started yet is no longer drawn with an aired episode, as in Taiga v1
  and v2.
- Time to complete in Statistics counts a series whose episode count is not known yet as its
  progress bar does. A series 20 weeks in with 19 episodes aired counted 12 episodes instead of 26.
- Settings > Application has a Rounded corners option. Turned off, the progress bars, badges,
  cards, search box and the boxes of the Profile page have square corners (#15).
- On Windows, the first episode after Discord starts shows on Discord. Akyuu sent it before
  Discord answered the connection, and Discord dropped it until the player was reopened (#14).
- Set as now playing holds while the same file plays. It went back to not recognized a few
  seconds later for a file of a later season, such as `Season 2 Special`, and the title it saved
  for the anime did not match the file the next time (#17).
- Specials and OVAs of a later season are recognized as in v1: `Season 2 Special` finds the 2nd
  season special. `Season 2 OVA 01` is no longer taken for the first episode of the 2nd season.
- Synopses no longer show the links to other anime as raw HTML, such as `<a href="...">`.
- A poster is kept when the server sends something that is not an image, such as an error page.
  It was replaced by that page, and Akyuu then asked for it again thousands of times a minute.
- The poster of an airing anime is checked once a week as intended. A reply that it had not
  changed did not count, so it was checked every time it was shown.
- Discord shows the episode when it is started or restarted while the episode plays, within 15
  seconds. Turning on Discord or sharing during an episode shows it right away. Both waited for
  the next episode before.
- The Discord settings say that activity sharing has to be on in Discord's Activity Privacy.
- The window no longer stops responding for up to 5 seconds when Discord takes the connection but
  does not answer it.
- A Kitsu library longer than one page is read in full. Kitsu encodes the link to the next page, which
  was not understood, so only the first 500 entries were read and the rest were removed from the
  list on the computer at every sync.
- An anime removed from the list and saved again before the next sync stays on the list. Saved with
  the same values, it was still removed from the service.
- Plural forms such as "2 episodes" are used on systems in any language, not only English, instead
  of "2 episode(s)".
- Kaffeine and QMPlay2 are detected on Linux.
- Exporting the list skips entries whose anime is missing instead of crashing, and writes `?` for an
  unknown episode count.
- AniList scores out of 10 with decimals show 0.0 and 10.0 like the other values.

## 0.6.1

- More release names are read right: a year before the season, as in `Show.2019.S02`, `Episode`
  in a title with no number after it, DTS-HD and Opus audio, a title after `-Group |`, volumes
  such as `Vol.4 & 5`, a special such as `12.5 - S00E02` with its title, and a version with a
  season episode such as `15v2 (S02E03)`.
- A series whose episode count is not known yet shows its progress against an estimate of 12, 26
  or 52 episodes, as v1 did, instead of a bar that looked nearly full after a few episodes. One
  with nothing watched has an empty bar.
- Media that is not recognized says so in the Now Playing panel, instead of showing as being
  watched, and shows an episode number only when its file name has one. A movie read as
  "Watching · Episode 1/?".

## 0.6.0

- The columns of Torrents grow with the font and are never narrower than their headers, which
  have the padding of the other lists. With a larger font, the headers ran into each other.
- Groups of settings and details have a title over a thin line instead of a box around them, in
  Settings, the anime details, Statistics and the Profile page.
- In the details of an anime, titles and tags that wrap onto more lines keep all of them. With a
  larger font or a narrower window, the next row was drawn over their last line.
- A folder made in the library folders while Akyuu runs is watched as well, so episodes put in it
  afterwards show as available without a scan. Before, only the first file that made the folder
  was noticed.
- The cards of the list are as round as the other cards and buttons of the window.
- Dates known only by month or year, as for anime that have not aired, show as "Oct 2027" or
  "2027" instead of nothing.
- The profile button opens a Profile page, which the statistics stay apart from. It shows the
  account with its avatar and banner, the episodes and time watched this week, the days in a row,
  the anime completed this year, what is airing with a countdown, what is upcoming, the available
  episodes in library folders, and what was recently watched. Airing This Week runs across the
  page as the next seven days side by side, each with its episodes, their time and number and the
  title over two lines, a dot on what is being watched, and the first four of a busy day with the
  rest a click away; what airs after the week is a line of links under it. A narrow window splits
  the days into even rows, and an empty week is one line with a link to this season. The sections
  have more room between them than between a title and its content. Upcoming is a timeline by the date each starts, and
  Recently Watched one by the day. Airing and Upcoming include the Planning list, and Upcoming
  shows only when something is upcoming. Each row has a small poster and opens
  the details of its anime. A long list shows its first rows and opens to the rest, and only the
  rows on the screen load their posters. The sections fill two columns evenly. The library is scanned when the page is first shown.
  The account is read again on the first sync of each session, which brings its avatar and banner
  (MyAnimeList has no banner), and a renamed account no longer keeps its old name. The pictures
  are kept on disk and checked once a day.
- Torrents can be sent to qBittorrent through its Web UI, in Settings > Torrents > Downloads.
  This works when qBittorrent runs without a window, such as `qbittorrent-nox`, or on another
  computer, and the download folder and an optional category always reach it. Test checks the
  address and the sign-in before saving. The password is kept with the other accounts.
- Clapper, Dragon Player, GNOME Videos (Totem), MPlayer, Parole and Showtime are detected on
  Linux. Showtime runs as Python, so a player started from a script is now known by the script.
- The Discord activity card is headed with the title being watched, such as "Watching
  Re:CREATORS", instead of "Watching Akyuu" (#14). Thanks to @Recehan-Slayer for pointing it
  out.
- The menus share one row with the search box and the buttons, which had a row of their own with
  only the synchronize button on its left, so the page starts higher up. The search box narrows
  in a small window instead of pushing the buttons out of sight.
- The progress bar of the anime list is larger and carries the episode count inside it, as the
  cards do, instead of a thin bar with the count next to it. It has rounded corners, as does the
  search box.
- The tabs above the anime list show their counts in a small badge, like the sidebar, instead
  of in parentheses.
- The sidebar follows the size of the application font, with 10 points at least. It was fixed
  at 10 points, so it looked small next to the rest of the window with a larger font.
- Episodes named like `Title - 07 (S01E07)`, as some groups do, are recognized. The number
  before the season and episode was read as part of the title, so the anime was not found.
- More file names are read right, and recognized: episode 1080 of One Piece is not taken for a
  resolution, `EAC-3` and `AC-3` are audio rather than episode 3, a checksum such as `ED204890`
  is not an ending, and a release group such as `Y-467` does not give the episode number.
- Files with an uppercase extension, such as `.MOV` from a phone or `.MKV`, are recognized.
  They were taken for something other than a video, so playing them went unnoticed and library
  scans skipped them.
- Opening a completed title that is being rewatched no longer sets its progress to 0, which
  was saved with OK. This happened with MyAnimeList and Kitsu, where such a title stays completed.
- List updates keep being sent when MyAnimeList or Kitsu cannot renew an expired sign-in. The
  update waiting for it was never finished, so the ones after it stayed in History until Akyuu
  was restarted. An update the service keeps refusing no longer holds back the others either.
  Thanks to @SGalazzo, who found both in Taiga.
- A Kitsu password and MyAnimeList notes keep their plus signs and percent signs. A plus sign
  became a space, so a Kitsu password with one could not sign in.
- Changing the update delay, its trigger or the confirmation in Settings applies to the episode
  that is playing. They applied from the next episode on. The time already watched still counts.
- Anime List in the sidebar no longer stays highlighted after another page is picked, and the
  page that is showing stays marked after a sync or a list update.
- The Type and Last updated columns of the anime list widen with a larger font or zoom, so
  "Special" and "7 months ago" are no longer cut short.
- The Title column of the anime list can be dragged wider or narrower; it filled the rest of the
  row and could not be resized. Dragging an edge moves it between its two columns only, and the
  widths are kept the next time.
- The names and values in Settings > Advanced keep apart, and its rows are easier to tell apart.
- The shortcut letters of menus are underlined only while Alt is held, as in Plasma, instead of
  all the time. List and Library have one now (Alt+L, Alt+B), and Services has S, as View had V
  as well.
- The values on the Statistics page start at the same place in every group, so the page reads as
  one table.
- The pages of Settings scroll, so the window opens smaller and can be made shorter. With a large
  font it could not be made shorter than its longest page, which took up most of the screen.
- Icons are drawn once on a scaled display, such as at 125% or 160%, instead of on every repaint.

## 0.5.0

- Seasons and Search can require or exclude types of titles as well as genres: TV, OVA, movie,
  special, ONA and music (#13). Thanks to @stefanostrowiak for the idea.
- Discord Rich Presence works on Windows and with the Vesktop Flatpak (#14). Thanks to
  @Recehan-Slayer for reporting it.
- Discord shows the anime as "Watching" with its title under your name, instead of "Playing
  Akyuu" (#14).
- A pressed menu choice no longer shows a second check mark, damaged genre settings are
  ignored, ampersands stay in genre chips, and the About dialog fits on a laptop screen.

## 0.4.0

- Settings > Application > Content decides what Seasons and Search show (#13). Adult titles
  can be shown, blurred until clicked, or hidden, and the View menu of both pages has the same
  choice. Each genre can be required or excluded, from the same tab or from the new Genres
  button, whose label counts the rules in use. Seasons and Search say how many titles were
  hidden. The settings hold the defaults; the Genres button and the View menu change them until
  Akyuu is closed, marked with a dot and a way back to the default.
- The title count of Seasons follows the search box.
- Switching Search or Seasons between the list and the cards no longer crashes Akyuu the next
  time the search box changes.
- Cards no longer show the title tooltip, which repeated what the card says and could open and
  close over and over under the cursor on Wayland.
- Settings: 0.3.0's View > Hide adult titles is read once. Whoever turned it off starts with
  adult titles shown; otherwise they stay hidden, which is the default.
- Known limitation: a signed in AniList or Kitsu account receives adult titles only when the
  account allows 18+ content, so Show and Blur have nothing to show otherwise.

## 0.3.0

- Seasons hides adult titles again, as Taiga did, and View > Hide adult titles shows them when
  turned off (#12). Thanks to @jonathancerqueira for asking for it.
- The availability bar shows which episodes are in the library folders (#11). It only counted
  the files, so a gap in the middle of a series appeared at the end. Thanks to
  @stefanostrowiak for reporting it.
- A file that holds several episodes, such as `01-02`, counts for all of them. Only the last one
  was marked as available.
- Media control on Linux reads the session bus with its own small D-Bus client, so Akyuu no
  longer needs libsystemd, elogind or basu, and one package works with or without systemd.
  `-DANISTHESIA_SD_BUS_PROVIDER` is gone.
- The owl's tune on Linux is played with `pw-play`, `paplay` or `aplay`, so Qt Multimedia and
  the media backend it brings along are no longer needed.

## 0.2.1

- Akyuu builds on systems without systemd, such as Artix, with sd-bus from elogind or basu
  (#9). Media control on Linux needs sd-bus, which was looked for in systemd only, so the build
  failed unless media control was turned off. Packagers can pick the provider with
  `-DANISTHESIA_SD_BUS_PROVIDER`. Thanks to @shingym00 for reporting it.
- Media played from a USB stick or another removable drive is detected on Linux. Desktops
  mount these drives under `/run/media`, which was skipped along with the rest of `/run`.
- Detection on Linux takes about a third less time, as the player list is prepared once per
  check and only the processes of known players are read further.
- Keep long AniList retry delays from overflowing into an immediate retry.
- Keep the saved detection interval between one and sixty seconds, as in Settings.
  A zero or negative value could make detection run continuously.
- The search filters can shrink in a narrow window or with a large font, so they do not
  squeeze the sidebar down to its icons. Their dropdowns keep the full labels readable.

## 0.2.0

- The search box says "Filter list" on the page Akyuu opens with. It said "Search", so typing a
  title there and pressing Enter filtered the list instead of searching the service, and found
  nothing on a new installation. Thanks to Arlen for finding it.
- The Now Playing panel hides a few seconds after the media is closed and the list is updated
  (#6). A question that is still waiting for an answer stays. Settings > Recognition can keep it
  until the next media as before, or show it only to ask for confirmation. Thanks to
  @stefanostrowiak for asking for it.
- A poster whose download fails, for example on a dropped connection, is tried again a minute
  later. It stayed empty until the page was opened again or the media changed.
- The sidebar can be dragged wider, up to one and a half times the width of its labels, and
  keeps that width the next time. It was held at 200 pixels.
- The System style follows a picked Light or Dark color scheme with styles that come in a dark
  variant, such as Adwaita-Dark behind qt6ct, by using the other variant directly. Boxes such as
  the search filters stayed dark on a light window. The style is then used without the proxy
  that qt6ct puts in front of it, so qt6ct's own adjustments do not apply to it.
- The search page searches the service a moment after typing stops at three characters or more,
  not only on Enter. Typing without Enter filtered the results already on the page, and found
  nothing on a new installation.
- AniList requests that hit the rate limit wait as long as AniList asks and are sent again,
  instead of failing.
- Torrent feeds have 30 seconds to answer, up from 10. Slow feeds failed now and then with
  "Operation timed out".
- An episode whose title cannot be read says so in its notification and on Now Playing, which
  were blank.
- The update delay waits while the player says it is paused, whether or not "Pause delay while
  player is not in focus" is on. An episode opened and left paused counted as watched.
- While the anime list is filtered, its tabs count the matches, so a title under another tab shows
  where it is.

## 0.1.1

- Build with GCC 15 and Qt 6.10, so that Fedora, openSUSE, Ubuntu and Debian can build Akyuu
  from source.
- Packages from a distribution's repository leave updates to its package manager.

## 0.1.0

- The first stable release. It contains the same changes as 0.1.0-beta.6; only the version
  changes. Beta users get it as an update, and stable users are not offered betas.

## 0.1.0-beta.6

- The statistics page no longer squeezes its groups in a short window (#1). Its text shrinks to
  fit, down to 80%, and the page scrolls below that. The sidebar narrows instead of covering the
  page on tiling window managers that ignore the minimum window size.
- Every page zooms with Ctrl+Shift and +, - or 0, or with Ctrl and the mouse wheel, on any
  keyboard layout. Each page keeps its own level; rows, cards, headers and posters grow with the
  text. Ctrl with +/- still changes the episode in the anime list.
- Add a light variant of the Akyuu style, picked with the Light color scheme. The color scheme
  applies to every style, and icons repaint when the palette changes.
- On Now Playing, History and Statistics, typing in the search box and pressing Enter searches
  the service.
- Sidebar pages change on a click, not while dragging over them.
- Keep media sessions of the same player apart, pause the update delay while the player is
  paused, and query media players in parallel.
- Keep tray notifications in the notification history.
- Build packages in GitHub Actions when a release is tagged, and build Akyuu with Nix.

## 0.1.0-beta.5

- Supply Debian/Ubuntu and Fedora/openSUSE packages alongside the AppImage and Arch package.
  AppImage, DEB and RPM builds share a private Qt and compiler runtime; Arch uses
  distribution libraries. Each format has its own update target.
- Supply a Windows x64 installer with Qt and the Microsoft Visual C++ runtime. Uninstalling
  removes installed application files while preserving user data and unrelated files.
- Build packages in GitHub Actions, test installed runtimes, and prepare a checked release draft
  after the platform checks pass. Publication remains a maintainer action.
- Include libraries omitted by desktop deployment defaults and collect the corresponding
  versioned third-party sources and licenses for every bundled Linux library. Check the
  produced source archive inventories, notices and checksums before creating a release draft.

macOS remains deferred. Linux desktop and media detection checks remain separate from package
installation checks; the earlier MPRIS and credential-storage limitations still apply.

## 0.1.0-beta.3

- Recognize Firefox, Chromium and Zen media titles without a page suffix. Browser titles without
  an episode number no longer become unknown anime, while known single-episode films remain
  eligible. A disabled provider still prevents ambiguous browser updates.
- Share release selection and downloads across platforms. Downloads match the system, processor
  and installation format, and are saved only after size and SHA-256 verification. Interrupted
  or invalid downloads preserve any existing destination file.
- Supply an x86_64 AppImage with Qt and compiler runtime libraries for other Linux distributions.
  The same package was checked in Ubuntu 24.04 and Fedora 44 containers without Qt installed;
  this covers startup and HTTPS, not every desktop integration or graphics driver.

Installation remains with the user or package manager. Windows and macOS binaries are not
provided. Multiple MPRIS sessions, paused countdowns, Flatpak detection and keyring storage
remain open, as described below.

## 0.1.0-beta.2

- Torrent notifications now follow the filtered selection, as in Taiga v1. Unselected or
  discarded files no longer trigger a notification just because their episode number is ahead
  of your progress.
- Installation instructions are in the wiki's existing build guide; the README stays concise.

The known limitations listed for beta.1 still apply.

## 0.1.0-beta.1

First Akyuu beta for Linux, based on Taiga's Qt rewrite. This release retains the upstream
history and licenses. It is intended for daily use and feedback while the remaining rough
edges are worked through.

### Included

- Anime lists and progress synchronization with AniList, Kitsu and MyAnimeList.
- Native Linux media detection through Anisthesia, MPRIS and focused-window information.
- Library management, seasonal browsing, torrent feeds and filters.
- Discord, IRC and HTTP sharing, list shortcuts, themes and tray operation.
- Numbered beta releases, a beta-aware update check and a local privacy notice before
  MyAnimeList authorization.

### Fixed

- Opening an episode with no configured player could recurse and crash. Existing library files
  now also respect the selected player.
- Leaving through the tray now saves window and list layout settings.
- Changing between unknown titles or different files for the same episode now resets the
  appropriate tracking state.
- Nested RSS fields no longer cause an otherwise readable feed to be discarded.
- Format replacement no longer repeats indefinitely when replacement text contains the search
  text.
- Account files on Unix use owner-only permissions. Debug output redacts session cookies.
- Detection handles player processes left running after their executable was replaced.

### Known limitations

- Multiple MPRIS sessions belonging to one process can mix title and URL information.
- Pausing playback does not pause the progress update countdown; focus restrictions are separate.
- Flatpak process identification and Chromium-family browser metadata are limited. Browser
  detection is disabled by default.
- Stored credentials are not encrypted; operating-system keyring integration is pending.
- This release targets Linux. Windows and clean Arch chroot builds have not been validated.

Back up important local data before testing migrations. When reporting a problem, include the
version, player, triggering steps and expected behavior. Remove credentials, account details
and private paths from attachments.
