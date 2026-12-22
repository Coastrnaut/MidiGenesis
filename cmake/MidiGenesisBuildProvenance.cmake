# Build provenance (MG-645): the source commit captured at configure time and the generated provenance header
# that mg_core reads (src/core/build_provenance.cpp). The values name the build only: compiler id and version, the
# configured /fp flag, the Qt flag and the source commit; never paths, user names or credentials.
#
# Source commit: `git rev-parse HEAD`, suffixed `-dirty` when `git status --porcelain` lists anything (modified, staged,
# deleted or untracked files that git does not ignore), `unknown` when git is missing or the directory is not a checkout.
# It is captured when the tree is configured; builds never re-run configure by themselves (CMAKE_SUPPRESS_REGENERATION),
# so a slot reports the commit of its last configure. Evidence builds configure fresh from a clean detached worktree.
#
# MG-2609: the exact Qt, Python, CMake and platform kit versions of the build. A value is a version, "unknown" (not found or
# not of the form of a version, so no path can get in) or "not_used" (no Qt in this build; no platform kit on this system).
#
# Script mode (used by the cli.r6_version_json test):
#   cmake -DMG_PROVENANCE_DIR=<dir> -P cmake/MidiGenesisBuildProvenance.cmake   ->   prints MG_SOURCE_COMMIT=<value>
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI

function(mg_capture_source_commit out_var dir)
    set(_commit "unknown")
    find_package(Git QUIET)
    if(GIT_EXECUTABLE AND IS_DIRECTORY "${dir}")
        execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --verify HEAD
            WORKING_DIRECTORY "${dir}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _head ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
        if(_rc EQUAL 0 AND _head MATCHES "^[0-9a-f]+$")
            execute_process(COMMAND "${GIT_EXECUTABLE}" status --porcelain
                WORKING_DIRECTORY "${dir}" RESULT_VARIABLE _src OUTPUT_VARIABLE _status ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
            if(NOT _src EQUAL 0)
                set(_commit "unknown")
            elseif(_status STREQUAL "")
                set(_commit "${_head}")
            else()
                set(_commit "${_head}-dirty")
            endif()
        endif()
    endif()
    set(${out_var} "${_commit}" PARENT_SCOPE)
endfunction()

# MG-2609: <value> when it has the form of a version (digits, dots, a short suffix), else "unknown".
function(mg_version_or_unknown out_var value)
    string(STRIP "${value}" _v)
    string(LENGTH "${_v}" _len)
    if(_len GREATER 48 OR NOT _v MATCHES "^[0-9]+(\\.[0-9]+)+[-+.0-9A-Za-z]*$")
        set(_v "unknown")
    endif()
    set(${out_var} "${_v}" PARENT_SCOPE)
endfunction()

# MG-2609: the version of the Python that the experiment scripts use (src/CMakeLists.txt); the product itself needs none.
function(mg_python_version out_var)
    find_program(MG_EXPERIMENT_PYTHON NAMES python3.12 python python3)
    set(_text "")
    if(MG_EXPERIMENT_PYTHON)
        execute_process(COMMAND "${MG_EXPERIMENT_PYTHON}" -I --version OUTPUT_VARIABLE _text ERROR_QUIET RESULT_VARIABLE _rc TIMEOUT 20)
        if(NOT _rc EQUAL 0)
            set(_text "")
        endif()
    endif()
    string(REGEX REPLACE "^Python " "" _text "${_text}")
    mg_version_or_unknown(_v "${_text}")
    set(${out_var} "${_v}" PARENT_SCOPE)
endfunction()

# MG-2609: the Windows SDK or the macOS SDK the compiler works with; "not_used" on other systems.
function(mg_platform_kit_version out_var)
    set(_kit "")
    if(WIN32)
        set(_kit "${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
        if(_kit STREQUAL "")
            string(REGEX REPLACE "[/\\\\]+$" "" _kit "$ENV{WindowsSDKVersion}")
        endif()
    elseif(APPLE)
        if("${CMAKE_OSX_SYSROOT}" MATCHES "MacOSX([0-9.]+)\\.sdk")
            set(_kit "${CMAKE_MATCH_1}")
        endif()
    else()
        set(${out_var} "not_used" PARENT_SCOPE)
        return()
    endif()
    mg_version_or_unknown(_v "${_kit}")
    set(${out_var} "${_v}" PARENT_SCOPE)
endfunction()

# Writes <out_dir>/midigenesis/build_provenance_config.h (rewritten only when its content changes, so a reconfigure at
# the same commit recompiles nothing). Reads MIDIGENESIS_BUILD_QT and the compiler variables of the calling project.
function(mg_build_provenance_header out_dir)
    mg_capture_source_commit(_commit "${PROJECT_SOURCE_DIR}")
    set(_fp "default")
    foreach(_flags IN ITEMS "${CMAKE_CXX_FLAGS}" "${CMAKE_CXX_FLAGS_RELEASE}")
        if(_flags MATCHES "[/-]fp:(precise|fast|strict)")
            set(_fp "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    if(MIDIGENESIS_BUILD_QT)
        set(_qt 1)
        mg_version_or_unknown(_qt_version "${Qt6_VERSION}")
    else()
        set(_qt 0)
        set(_qt_version "not_used")
    endif()
    set(_id "${CMAKE_CXX_COMPILER_ID}")
    if(_id STREQUAL "")
        set(_id "unknown")
    endif()
    set(_ver "${CMAKE_CXX_COMPILER_VERSION}")
    if(_ver STREQUAL "")
        set(_ver "unknown")
    endif()
    mg_python_version(_python)
    mg_version_or_unknown(_cmake "${CMAKE_VERSION}")
    mg_platform_kit_version(_kit)
    file(CONFIGURE OUTPUT "${out_dir}/midigenesis/build_provenance_config.h" CONTENT
"// Generated by cmake/MidiGenesisBuildProvenance.cmake at configure time (MG-645). Do not edit.
#pragma once
#define MG_BUILD_COMPILER_ID \"${_id}\"
#define MG_BUILD_COMPILER_VERSION \"${_ver}\"
#define MG_BUILD_FP_FLAG \"${_fp}\"
#define MG_BUILD_QT ${_qt}
#define MG_BUILD_SOURCE_COMMIT \"${_commit}\"
#define MG_BUILD_QT_VERSION \"${_qt_version}\"
#define MG_BUILD_PYTHON_VERSION \"${_python}\"
#define MG_BUILD_CMAKE_VERSION \"${_cmake}\"
#define MG_BUILD_PLATFORM_KIT_VERSION \"${_kit}\"
")
    message(STATUS "MidiGenesis build provenance: ${_id} ${_ver}, /fp ${_fp}, qt ${_qt}, source ${_commit}")
    message(STATUS "MidiGenesis toolchain: Qt ${_qt_version}, Python ${_python}, CMake ${_cmake}, platform kit ${_kit}")
endfunction()

if(CMAKE_SCRIPT_MODE_FILE AND CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    if(NOT DEFINED MG_PROVENANCE_DIR)
        message(FATAL_ERROR "usage: cmake -DMG_PROVENANCE_DIR=<dir> -P MidiGenesisBuildProvenance.cmake")
    endif()
    mg_capture_source_commit(_mg_commit "${MG_PROVENANCE_DIR}")
    message("MG_SOURCE_COMMIT=${_mg_commit}")
endif()
