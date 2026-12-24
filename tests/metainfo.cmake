# Copyright (C) 2026, cenky <cenkkgl@gmail.com>
#
# Checks that the newest release in the AppStream metadata is the version in config.h,
# so a version bump cannot ship with stale metadata. Prereleases are not listed there.
# Usage: cmake -DCONFIG_H=... -DMETAINFO=... -P metainfo.cmake

file(READ "${CONFIG_H}" config)
foreach(part MAJOR MINOR PATCH)
	if (NOT config MATCHES "#define AKYUU_VERSION_${part} +([0-9]+)")
		message(FATAL_ERROR "AKYUU_VERSION_${part} not found in ${CONFIG_H}")
	endif()
	set(${part} "${CMAKE_MATCH_1}")
endforeach()
if (NOT config MATCHES "#define AKYUU_VERSION_PRE +\"([^\"]*)\"")
	message(FATAL_ERROR "AKYUU_VERSION_PRE not found in ${CONFIG_H}")
endif()
if (NOT CMAKE_MATCH_1 STREQUAL "")
	message(STATUS "Prerelease ${CMAKE_MATCH_1}: not checked")
	return()
endif()
set(version "${MAJOR}.${MINOR}.${PATCH}")

file(READ "${METAINFO}" metainfo)
if (NOT metainfo MATCHES "<release version=\"([^\"]+)\" date=\"([0-9-]+)\"")
	message(FATAL_ERROR "No release found in ${METAINFO}")
endif()
if (NOT CMAKE_MATCH_1 STREQUAL version)
	message(FATAL_ERROR
		"The newest release in ${METAINFO} is ${CMAKE_MATCH_1}, but config.h says ${version}. "
		"Add <release version=\"${version}\" date=\"YYYY-MM-DD\"> at the top of <releases>.")
endif()
message(STATUS "Metainfo lists ${version} (${CMAKE_MATCH_2})")
