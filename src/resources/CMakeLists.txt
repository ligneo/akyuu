add_library(akyuu-resources STATIC)

target_sources(akyuu-resources PUBLIC
	deps.qrc
	gql.qrc
	icons.qrc
	styles.qrc
	sql.qrc
)

if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
	target_sources(akyuu PRIVATE
		akyuu.manifest
		akyuu.rc
	)
elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")
	include(GNUInstallDirs)
	install(FILES io.github.ligneo.Akyuu.desktop
		DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
	)
	install(FILES icons/akyuu.png
		DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
		RENAME io.github.ligneo.Akyuu.png
	)
	install(FILES io.github.ligneo.Akyuu.metainfo.xml
		DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo
	)
	install(FILES akyuu.1
		DESTINATION ${CMAKE_INSTALL_MANDIR}/man1
	)

	if (AKYUU_BUILD_TESTS AND BUILD_TESTING)
		set(metainfo ${CMAKE_CURRENT_SOURCE_DIR}/io.github.ligneo.Akyuu.metainfo.xml)
		add_test(NAME metainfo-version COMMAND ${CMAKE_COMMAND}
			-DCONFIG_H=${CMAKE_SOURCE_DIR}/src/akyuu/config.h
			-DMETAINFO=${metainfo}
			-P ${CMAKE_SOURCE_DIR}/tests/metainfo.cmake
		)
		find_program(APPSTREAMCLI appstreamcli)
		if (APPSTREAMCLI)
			add_test(NAME metainfo-validate COMMAND ${APPSTREAMCLI} validate --no-net ${metainfo})
		endif()
	endif()
endif()

target_link_libraries(akyuu-resources
	akyuu-config
)
