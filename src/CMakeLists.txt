include(QtSetup)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

add_executable(akyuu)

target_sources(akyuu PRIVATE
	base/atf.cpp
	base/atf.hpp
	base/chrono.cpp
	base/chrono.hpp
	base/file.cpp
	base/file.hpp
	base/form.cpp
	base/form.hpp
	base/log.cpp
	base/log.hpp
	base/preprocessor.h
	base/rss.cpp
	base/rss.hpp
	base/settings.cpp
	base/settings.hpp
	base/string.cpp
	base/string.hpp
	base/xml.cpp
	base/xml.hpp

	compat/anime.cpp
	compat/anime.hpp
	compat/common.cpp
	compat/common.hpp
	compat/history.cpp
	compat/history.hpp
	compat/list.cpp
	compat/list.hpp
	compat/settings.cpp
	compat/settings.hpp

	link/discord.cpp
	link/http.cpp
	link/http.hpp
	link/discord.hpp

	media/anime_db.cpp
	media/anime_db.hpp
	media/anime_db_upgrade.cpp
	media/anime_db_upgrade.hpp
	media/anime_history.cpp
	media/anime_history.hpp
	media/anime_history_item.hpp
	media/anime_list_export.cpp
	media/anime_list_export.hpp
	media/anime_list_utils.cpp
	media/anime_list_utils.hpp
	media/anime_list.hpp
	media/anime_season.cpp
	media/anime_season.hpp
	media/anime_settings.hpp
	media/anime_stats.cpp
	media/anime_stats.hpp
	media/anime_utils.cpp
	media/anime_utils.hpp
	media/genre_rules.cpp
	media/genre_rules.hpp
	media/anime.hpp

	sync/anilist/anilist.cpp
	sync/anilist/anilist.hpp
	sync/anilist/anilist_auth.cpp
	sync/anilist/anilist_error.cpp
	sync/anilist/anilist_error.hpp
	sync/anilist/anilist_parsers.cpp
	sync/anilist/anilist_parsers.hpp
	sync/anilist/anilist_ratings.cpp
	sync/anilist/anilist_ratings.hpp
	sync/anilist/anilist_utils.cpp
	sync/anilist/anilist_utils.hpp
	sync/kitsu/kitsu.cpp
	sync/kitsu/kitsu.hpp
	sync/kitsu/kitsu_auth.cpp
	sync/kitsu/kitsu_error.cpp
	sync/kitsu/kitsu_error.hpp
	sync/kitsu/kitsu_parsers.cpp
	sync/kitsu/kitsu_parsers.hpp
	sync/kitsu/kitsu_ratings.cpp
	sync/kitsu/kitsu_ratings.hpp
	sync/kitsu/kitsu_utils.cpp
	sync/kitsu/kitsu_utils.hpp
	sync/myanimelist/myanimelist.cpp
	sync/myanimelist/myanimelist.hpp
	sync/myanimelist/myanimelist_auth.cpp
	sync/myanimelist/myanimelist_error.cpp
	sync/myanimelist/myanimelist_error.hpp
	sync/myanimelist/myanimelist_parsers.cpp
	sync/myanimelist/myanimelist_parsers.hpp
	sync/myanimelist/myanimelist_ratings.cpp
	sync/myanimelist/myanimelist_ratings.hpp
	sync/myanimelist/myanimelist_utils.cpp
	sync/myanimelist/myanimelist_utils.hpp
	sync/queue.cpp
	sync/queue.hpp
	sync/service.cpp
	sync/service.hpp

	akyuu/accounts.cpp
	akyuu/autostart.hpp
	akyuu/accounts.hpp
	akyuu/application.cpp
	akyuu/application.hpp
	akyuu/config.h
	akyuu/network.cpp
	akyuu/network.hpp
	akyuu/hoot.cpp
	akyuu/hoot.hpp
	akyuu/path.cpp
	akyuu/path.hpp
	akyuu/release_selection.cpp
	akyuu/release_selection.hpp
	akyuu/update_package.cpp
	akyuu/update_package.hpp
	akyuu/update_service.cpp
	akyuu/update_service.hpp
	akyuu/session.cpp
	akyuu/session.hpp
	akyuu/script.cpp
	akyuu/script.hpp
	akyuu/settings.cpp
	akyuu/settings.hpp
	akyuu/version.cpp
	akyuu/version.hpp

	track/episode.cpp
	track/availability.cpp
	track/availability.hpp
	track/library.cpp
	track/library.hpp
	track/feed.cpp
	track/feed_aggregator.cpp
	track/feed_aggregator.hpp
	track/feed_archive.cpp
	track/feed_archive.hpp
	track/feed_filter.cpp
	track/feed_filter.hpp
	track/feed_filter_manager.cpp
	track/feed_filter_manager.hpp
	track/feed_filter_util.cpp
	track/feed_filter_util.hpp
	track/feed.hpp
	track/episode.hpp
	track/episode_compare.cpp
	track/episode_compare.hpp
	track/media.cpp
	track/media.hpp
	track/media_candidates.cpp
	track/media_candidates.hpp
	track/media_player.cpp
	track/media_player.hpp
	track/media_stream.cpp
	track/media_stream.hpp
	track/play.cpp
	track/play.hpp
	track/qbittorrent.cpp
	track/qbittorrent.hpp
	track/recognition.cpp
	track/recognition.hpp
	track/recognition_cache.cpp
	track/recognition_cache.hpp
	track/recognition_normalize.cpp
	track/recognition_normalize.hpp
	track/recognition_path.cpp
	track/recognition_path.hpp
	track/recognition_relations.cpp
	track/recognition_relations.hpp
	track/recognition_title.cpp
	track/recognition_validate.cpp
	track/recognition_validate.hpp
	track/scanner.cpp
	track/scanner.hpp
	track/update_decision.cpp
	track/update_decision.hpp
	track/update_session.cpp
	track/update_session.hpp
	track/update_state.hpp
	track/update_trigger.hpp

	main.cpp
)

# Only the package target policy changes between Linux distribution builds.
set_source_files_properties(akyuu/update_package.cpp PROPERTIES COMPILE_DEFINITIONS
	"$<$<STREQUAL:$<TARGET_PROPERTY:NAME>,akyuu>:AKYUU_PACKAGE_FORMAT=\"${AKYUU_PACKAGE_FORMAT}\">"
)

target_link_libraries(akyuu PRIVATE
	Qt6::Core
	Qt6::Gui
	Qt6::Network
	Qt6::Sql
	Qt6::Widgets
	akyuu-config
	akyuu-deps
	akyuu-gui
	akyuu-resources
)

if (AKYUU_PORTABLE)
	target_compile_definitions(akyuu PRIVATE AKYUU_PORTABLE)
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
	target_sources(akyuu PRIVATE akyuu/autostart_win.cpp)
else()
	target_sources(akyuu PRIVATE akyuu/autostart.cpp)
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
	set_target_properties(akyuu PROPERTIES OUTPUT_NAME Akyuu)
	set_target_properties(akyuu PROPERTIES WIN32_EXECUTABLE ON)
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
	find_package(Qt6 REQUIRED COMPONENTS DBus)
	target_sources(akyuu PRIVATE
		link/irc.cpp
		link/irc.hpp
		track/media_focus.cpp
		track/media_focus.hpp
	)
	target_link_libraries(akyuu PRIVATE Qt6::DBus)

	include(GNUInstallDirs)
	install(TARGETS akyuu RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

add_subdirectory(gui)
add_subdirectory(resources)

qt_add_translations(akyuu
	SOURCE_TARGETS akyuu-gui
	TS_FILE_BASE akyuu
	TS_FILE_DIR resources/translations
	LUPDATE_OPTIONS -no-obsolete -locations none
)

if (AKYUU_BUILD_TESTS AND BUILD_TESTING)
	add_executable(akyuu-release-selection-tests
		${CMAKE_SOURCE_DIR}/tests/release_selection/release_selection.cpp
		akyuu/release_selection.cpp
		akyuu/update_package.cpp
	)
	set_target_properties(akyuu-release-selection-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_compile_definitions(akyuu-release-selection-tests PRIVATE AKYUU_PACKAGE_FORMAT="source")
	target_link_libraries(akyuu-release-selection-tests PRIVATE Qt6::Core semaver)
	add_test(NAME release-selection COMMAND akyuu-release-selection-tests)

	add_executable(akyuu-form-tests
		${CMAKE_SOURCE_DIR}/tests/form.cpp
		base/form.cpp
	)
	set_target_properties(akyuu-form-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_include_directories(akyuu-form-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-form-tests PRIVATE Qt6::Core)
	add_test(NAME form COMMAND akyuu-form-tests)

	add_executable(akyuu-qbittorrent-tests
		${CMAKE_SOURCE_DIR}/tests/qbittorrent.cpp
		base/form.cpp
		track/qbittorrent.cpp
		track/qbittorrent.hpp
	)
	set_target_properties(akyuu-qbittorrent-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_include_directories(akyuu-qbittorrent-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-qbittorrent-tests PRIVATE Qt6::Core Qt6::Network)
	add_test(NAME qbittorrent COMMAND akyuu-qbittorrent-tests)

	add_executable(akyuu-private-settings-tests
		${CMAKE_SOURCE_DIR}/tests/private_settings.cpp
		base/settings.cpp
	)
	set_target_properties(akyuu-private-settings-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_include_directories(akyuu-private-settings-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-private-settings-tests PRIVATE Qt6::Core)
	add_test(NAME private-settings COMMAND akyuu-private-settings-tests)
	add_executable(akyuu-streaming-tests
		${CMAKE_SOURCE_DIR}/tests/streaming/streaming.cpp
		track/media_stream.cpp
	)
	set_target_properties(akyuu-streaming-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_include_directories(akyuu-streaming-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-streaming-tests PRIVATE Qt6::Core Qt6::Network anitomy)
	add_test(NAME streaming COMMAND akyuu-streaming-tests)
	add_executable(akyuu-episode-compare-tests
		${CMAKE_SOURCE_DIR}/tests/episode_compare.cpp
		track/episode.cpp
		track/episode_compare.cpp
		base/string.cpp
	)
	set_target_properties(akyuu-episode-compare-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_include_directories(akyuu-episode-compare-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-episode-compare-tests PRIVATE Qt6::Core anitomy nstd)
	add_test(NAME episode-compare COMMAND akyuu-episode-compare-tests)
	add_executable(akyuu-recognition-title-tests
		${CMAKE_SOURCE_DIR}/tests/recognition_title.cpp
		track/episode.cpp
		track/recognition_normalize.cpp
		track/recognition_title.cpp
		track/recognition_validate.cpp
		base/string.cpp
	)
	set_target_properties(akyuu-recognition-title-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_include_directories(akyuu-recognition-title-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-recognition-title-tests PRIVATE Qt6::Core anitomy nstd utf8proc)
	add_test(NAME recognition-title COMMAND akyuu-recognition-title-tests)
	add_executable(akyuu-title-filter-tests
		${CMAKE_SOURCE_DIR}/tests/title_filter.cpp
		gui/utils/title_filter.cpp
		track/recognition_normalize.cpp
		base/string.cpp
	)
	set_target_properties(akyuu-title-filter-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-title-filter-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-title-filter-tests PRIVATE Qt6::Core nstd utf8proc)
	add_test(NAME title-filter COMMAND akyuu-title-filter-tests)
	add_executable(akyuu-html-tags-tests
		${CMAKE_SOURCE_DIR}/tests/html_tags.cpp
		base/string.cpp
	)
	set_target_properties(akyuu-html-tags-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-html-tags-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-html-tags-tests PRIVATE Qt6::Core nstd)
	add_test(NAME html-tags COMMAND akyuu-html-tags-tests)
	add_executable(akyuu-genre-rules-tests
		${CMAKE_SOURCE_DIR}/tests/genre_rules.cpp
		media/genre_rules.cpp
	)
	set_target_properties(akyuu-genre-rules-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-genre-rules-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	add_test(NAME genre-rules COMMAND akyuu-genre-rules-tests)
	add_executable(akyuu-media-candidates-tests
		${CMAKE_SOURCE_DIR}/tests/media_candidates.cpp
		track/media_candidates.cpp
	)
	set_target_properties(akyuu-media-candidates-tests PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
	)
	target_include_directories(akyuu-media-candidates-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	# Anisthesia leaves its Windows sources to the program that uses them, so the test needs the
	# same definitions as Akyuu (UNICODE and the rest)
	target_link_libraries(akyuu-media-candidates-tests PRIVATE anisthesia akyuu-config Qt6::Core)
	add_test(NAME media-candidates COMMAND akyuu-media-candidates-tests)
	if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
		add_executable(akyuu-dbus-wire-tests
			${CMAKE_SOURCE_DIR}/tests/dbus_wire.cpp
			${CMAKE_SOURCE_DIR}/deps/anisthesia/src/lin_dbus.cpp
		)
		set_target_properties(akyuu-dbus-wire-tests PROPERTIES
			RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
		)
		target_include_directories(akyuu-dbus-wire-tests PRIVATE ${CMAKE_SOURCE_DIR}/deps/anisthesia/include)
		add_test(NAME dbus-wire COMMAND akyuu-dbus-wire-tests)
	endif()
	add_executable(akyuu-update-service-tests
		${CMAKE_SOURCE_DIR}/tests/update_service.cpp
		akyuu/update_service.cpp
		akyuu/update_service.hpp
		akyuu/update_package.cpp
		akyuu/release_selection.cpp
	)
	set_target_properties(akyuu-update-service-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-update-service-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_compile_definitions(akyuu-update-service-tests PRIVATE AKYUU_PACKAGE_FORMAT="source")
	target_link_libraries(akyuu-update-service-tests PRIVATE Qt6::Core Qt6::Network semaver)
	add_test(NAME update-service COMMAND akyuu-update-service-tests)
	add_executable(akyuu-availability-tests
		${CMAKE_SOURCE_DIR}/tests/availability.cpp
		track/availability.cpp
	)
	set_target_properties(akyuu-availability-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-availability-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-availability-tests PRIVATE Qt6::Core)
	add_test(NAME availability COMMAND akyuu-availability-tests)
	add_executable(akyuu-progress-ratio-tests ${CMAKE_SOURCE_DIR}/tests/progress_ratio.cpp)
	set_target_properties(akyuu-progress-ratio-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-progress-ratio-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	add_test(NAME progress-ratio COMMAND akyuu-progress-ratio-tests)
	add_executable(akyuu-episode-buttons-tests
		${CMAKE_SOURCE_DIR}/tests/episode_buttons.cpp
		gui/common/episode_button_layout.cpp
	)
	set_target_properties(akyuu-episode-buttons-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-episode-buttons-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-episode-buttons-tests PRIVATE Qt6::Core)
	add_test(NAME episode-buttons COMMAND akyuu-episode-buttons-tests)
	add_executable(akyuu-anime-db-upgrade-tests
		${CMAKE_SOURCE_DIR}/tests/anime_db_upgrade.cpp
		media/anime_db_upgrade.cpp
		resources/sql.qrc
	)
	set_target_properties(akyuu-anime-db-upgrade-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-anime-db-upgrade-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-anime-db-upgrade-tests PRIVATE Qt6::Core Qt6::Sql)
	add_test(NAME anime-db-upgrade COMMAND akyuu-anime-db-upgrade-tests)
	add_executable(akyuu-v1-import-tests
		${CMAKE_SOURCE_DIR}/tests/v1_import.cpp
		base/chrono.cpp
		base/file.cpp
		base/string.cpp
		base/xml.cpp
		compat/anime.cpp
		compat/common.cpp
		compat/history.cpp
	)
	set_target_properties(akyuu-v1-import-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_include_directories(akyuu-v1-import-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(akyuu-v1-import-tests PRIVATE Qt6::Core nstd)
	add_test(NAME v1-import COMMAND akyuu-v1-import-tests)
	add_executable(akyuu-deployment-tests ${CMAKE_SOURCE_DIR}/tests/deployment.cpp)
	set_target_properties(akyuu-deployment-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
	target_link_libraries(akyuu-deployment-tests PRIVATE Qt6::Gui Qt6::Network Qt6::Sql Qt6::Svg)
	add_test(NAME deployment COMMAND akyuu-deployment-tests)
	set_tests_properties(deployment PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

endif()
