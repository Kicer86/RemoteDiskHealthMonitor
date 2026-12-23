cmake_minimum_required(VERSION 3.16)

set(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(ROOT_CMAKELISTS_PATH "${PROJECT_ROOT}/CMakeLists.txt")

if(NOT DEFINED NEW_VERSION OR NEW_VERSION STREQUAL "")
    message(FATAL_ERROR "Set NEW_VERSION, for example: cmake -DNEW_VERSION=0.4.0 -DCHANGELOG_FILE=packaging/release-notes/0.4.0.md -P packaging/bump-version.cmake")
endif()

if(NOT NEW_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "NEW_VERSION must use x.y.z format, got: ${NEW_VERSION}")
endif()

set(changelog_args "")
set(has_changelog_notes FALSE)

if(DEFINED CHANGELOG_FILE AND NOT CHANGELOG_FILE STREQUAL "")
    if(IS_ABSOLUTE "${CHANGELOG_FILE}")
        set(resolved_changelog_file "${CHANGELOG_FILE}")
    else()
        set(resolved_changelog_file "${PROJECT_ROOT}/${CHANGELOG_FILE}")
    endif()

    if(NOT EXISTS "${resolved_changelog_file}")
        message(FATAL_ERROR "CHANGELOG_FILE does not exist: ${resolved_changelog_file}")
    endif()

    list(APPEND changelog_args "-DCHANGELOG_FILE=${resolved_changelog_file}")
    set(has_changelog_notes TRUE)
endif()

if(DEFINED CHANGELOG_TEXT AND NOT CHANGELOG_TEXT STREQUAL "")
    string(REPLACE ";" "\\;" escaped_changelog_text "${CHANGELOG_TEXT}")
    list(APPEND changelog_args "-DCHANGELOG_TEXT=${escaped_changelog_text}")
    set(has_changelog_notes TRUE)
endif()

if(NOT has_changelog_notes AND NOT ALLOW_GENERIC_CHANGELOG)
    message(FATAL_ERROR "Provide CHANGELOG_FILE or CHANGELOG_TEXT so Debian/RPM changelogs contain curated release notes. Set ALLOW_GENERIC_CHANGELOG=ON only for mechanical test bumps.")
endif()

if(ALLOW_GENERIC_CHANGELOG)
    list(APPEND changelog_args "-DALLOW_GENERIC_CHANGELOG=ON")
endif()

file(READ "${ROOT_CMAKELISTS_PATH}" root_cmakelists)
string(REGEX MATCH
    "(project\\([^)]*VERSION[ \t\r\n]+)([0-9]+\\.[0-9]+\\.[0-9]+)"
    project_version_match
    "${root_cmakelists}"
)

if(NOT project_version_match)
    message(FATAL_ERROR "Could not find project(... VERSION x.y.z) in ${ROOT_CMAKELISTS_PATH}")
endif()

set(old_project_version "${CMAKE_MATCH_2}")
set(project_version_prefix "${CMAKE_MATCH_1}")
set(new_project_version_match "${project_version_prefix}${NEW_VERSION}")
string(REPLACE "${project_version_match}" "${new_project_version_match}" updated_cmakelists "${root_cmakelists}")

if(NOT root_cmakelists STREQUAL updated_cmakelists)
    file(WRITE "${ROOT_CMAKELISTS_PATH}" "${updated_cmakelists}")
    message(STATUS "Updated project version ${old_project_version} -> ${NEW_VERSION}")
else()
    message(STATUS "Project version already set to ${NEW_VERSION}")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" ${changelog_args} -P "${PROJECT_ROOT}/packaging/sync-package-version.cmake"
    WORKING_DIRECTORY "${PROJECT_ROOT}"
    RESULT_VARIABLE sync_result
)

if(NOT sync_result EQUAL 0)
    message(FATAL_ERROR "Package metadata synchronization failed")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -DVERIFY_ONLY=ON -DREQUIRE_CHANGELOG=ON -P "${PROJECT_ROOT}/packaging/sync-package-version.cmake"
    WORKING_DIRECTORY "${PROJECT_ROOT}"
    RESULT_VARIABLE verify_result
)

if(NOT verify_result EQUAL 0)
    message(FATAL_ERROR "Package metadata verification failed")
endif()
