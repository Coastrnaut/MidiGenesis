# MG-856: install-time Qt third-party attribution page (owner decision OD-3, 2026-12-01). Formerly
# scripts/qt_attribution.py run by Python from install(CODE); now `mg_repo_check qt-attribution generate`.
#
# Inputs (set by the install(CODE) block of cmake/MidiGenesisInstall.cmake, or with -D for `cmake -P`):
#   MG_QT_ATTRIBUTION_TOOL  path of mg_repo_check
#   MG_QT_DOCS              Qt documentation installed with Qt (e.g. <Qt>/Docs/Qt-6.11.1); never downloaded
#   MG_QT_PACKAGE           install prefix to read the shipped Qt files from and write the page into
#   MG_QT_ROOT              repository root (optional; passed as --root)
#
# Writes <MG_QT_PACKAGE>/share/midigenesis/licenses/Qt-third-party-attributions.html. Any failure (unmapped Qt file,
# a documentation page without its license text, missing documentation) stops the install with FATAL_ERROR so that a
# new Qt module always gets a license review; a missing page also fails the package check (check-package). Offline.
#
# MG-1020 (finding F-1020-1): the install prefix may hold any character. On Windows mg_repo_check gets its command line in
# the ANSI code page, which cannot carry every folder name, so the tool is started inside the prefix and is given
# "--package ." instead of the prefix itself.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
foreach(_mg_var MG_QT_ATTRIBUTION_TOOL MG_QT_DOCS MG_QT_PACKAGE)
    if(NOT DEFINED ${_mg_var} OR "${${_mg_var}}" STREQUAL "")
        message(FATAL_ERROR "qt_attribution.cmake: ${_mg_var} is not set (OD-3)")
    endif()
endforeach()
if(NOT EXISTS "${MG_QT_ATTRIBUTION_TOOL}")
    message(FATAL_ERROR "Qt third-party attribution page could not be generated (OD-3): ${MG_QT_ATTRIBUTION_TOOL} not found; build mg_repo_check first")
endif()
# The tool runs in another folder, so paths given relative to this one are made absolute first.
foreach(_mg_var MG_QT_ATTRIBUTION_TOOL MG_QT_DOCS MG_QT_PACKAGE)
    get_filename_component(${_mg_var} "${${_mg_var}}" ABSOLUTE)
endforeach()
if(NOT IS_DIRECTORY "${MG_QT_PACKAGE}")
    message(FATAL_ERROR "Qt third-party attribution page could not be generated (OD-3): package directory not found: ${MG_QT_PACKAGE}")
endif()
set(_mg_root_args)
if(DEFINED MG_QT_ROOT AND NOT "${MG_QT_ROOT}" STREQUAL "")
    get_filename_component(MG_QT_ROOT "${MG_QT_ROOT}" ABSOLUTE)
    set(_mg_root_args --root "${MG_QT_ROOT}")
endif()
execute_process(COMMAND "${MG_QT_ATTRIBUTION_TOOL}" qt-attribution ${_mg_root_args} generate
                        --qt-docs "${MG_QT_DOCS}" --package .
                WORKING_DIRECTORY "${MG_QT_PACKAGE}" RESULT_VARIABLE _mg_attr_rc)
if(NOT _mg_attr_rc EQUAL 0)
    message(FATAL_ERROR "Qt third-party attribution page could not be generated (OD-3)")
endif()
