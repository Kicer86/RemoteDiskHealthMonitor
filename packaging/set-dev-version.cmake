# Marks package metadata as a development build which precedes the current project version.
# It modifies packaging files in place and is meant for throw-away checkouts (CI), do not
# commit its results.
#
#   cmake -DDEV_NUMBER=123 -P packaging/set-dev-version.cmake
#
# For project version 0.4.0 packages get versions:
#   deb, rpm: 0.4.0~dev123   ('~' sorts before 0.4.0)
#   pacman:   0.4.0dev123    (pacman has no '~', but a letter suffix sorts before 0.4.0)

cmake_minimum_required(VERSION 3.16)

set(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")

if(NOT DEV_NUMBER MATCHES "^[0-9]+$")
    message(FATAL_ERROR "DEV_NUMBER must be a number, got: '${DEV_NUMBER}'")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -DPRINT_VERSION=ON -P "${CMAKE_CURRENT_LIST_DIR}/sync-package-version.cmake"
    OUTPUT_VARIABLE project_version
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE version_result
)

if(NOT version_result EQUAL 0 OR project_version STREQUAL "")
    message(FATAL_ERROR "Could not read project version")
endif()

set(dev_version "${project_version}~dev${DEV_NUMBER}")
set(pacman_dev_version "${project_version}dev${DEV_NUMBER}")
string(TIMESTAMP debian_date "%a, %d %b %Y %H:%M:%S +0000" UTC)

function(_replace_line path pattern replacement)
    file(READ "${path}" content)
    string(REGEX REPLACE "(^|\n)${pattern}[^\n]*" "\\1${replacement}" new_content "${content}")

    if(content STREQUAL new_content)
        message(FATAL_ERROR "Could not set development version in ${path}")
    endif()

    file(WRITE "${path}" "${new_content}")
endfunction()

foreach(component rdhm-agent rdhm-monitor)
    _replace_line("${PROJECT_ROOT}/packaging/rpm/${component}.spec" "Version:" "Version:        ${dev_version}")
    _replace_line("${PROJECT_ROOT}/packaging/arch/${component}/PKGBUILD" "pkgver=" "pkgver=${pacman_dev_version}")

    # Debian takes package version from the first changelog entry
    set(changelog_path "${PROJECT_ROOT}/packaging/deb/${component}/debian/changelog")
    file(READ "${changelog_path}" changelog)
    file(WRITE "${changelog_path}"
"${component} (${dev_version}-1) unstable; urgency=medium

  * Development build.

 -- Michał Walenciak <michalwalenciak@gmail.com>  ${debian_date}

${changelog}")
endforeach()

message(STATUS "Package metadata set to development version ${dev_version}")
