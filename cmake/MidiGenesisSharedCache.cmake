# Share compiled product code between the build slots (opt-in, MIDIGENESIS_SCCACHE_SHARED, default OFF).
#
# Why: sccache keys an object by the worktree's absolute path, so a file compiled in slot-1 is compiled again in slot-2.
# sccache can ignore listed base folders, but then it also ignores them inside string literals: a test that compiles in
# MG_FIXTURE_DIR or __FILE__ would get an object that reads ANOTHER slot's files. Only code without such paths may share.
#
# How: the targets under src/ and tools/ use a second sccache server with its own port, cache folder and settings file.
# Everything else (all tests) keeps the normal launcher, server and cache, unchanged. The second server:
#   - ignores the slot folders <main>/.claude/worktrees/slot-1 .. slot-8 (basedirs);
#   - has the preprocessor ("direct") mode off: with it on, a repeated hit returns the header list of the slot that
#     compiled first, Ninja then watches that slot's headers and misses edits in this one (measured 2026-12-12).
# A branch without this file never reaches the second server, so old and new branches can build side by side.
#
# Checked at every configure: a target whose sources use __FILE__ or source_location, or whose compile definitions hold
# the source or build folder, is not shared and is named in a status line. The same words in a project header stop all
# sharing. A checkout that is not a slot never shares. Nothing here starts or runs sccache.

option(MIDIGENESIS_SCCACHE_SHARED "Share compiled src/ and tools/ objects between build slots (needs MIDIGENESIS_SCCACHE)" OFF)
set(MG_SHARED_CACHE_PORT 4227 CACHE STRING "Port of the second sccache server used for shared product objects")
mark_as_advanced(MG_SHARED_CACHE_PORT)
set(_MG_PATH_WORDS "__FILE__|__BASE_FILE__|source_location|[^_a-zA-Z]assert[(]")

# Every compiled target of a directory and its subdirectories.
function(_mg_shared_cache_targets dir out)
    get_property(found DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    get_property(subdirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(sub IN LISTS subdirs)
        _mg_shared_cache_targets("${sub}" more)
        list(APPEND found ${more})
    endforeach()
    set(${out} "${found}" PARENT_SCOPE)
endfunction()

# Empty when the target may share, otherwise the reason it may not.
function(_mg_shared_cache_refusal target out)
    set(${out} "" PARENT_SCOPE)
    set(settings "")
    foreach(property IN ITEMS COMPILE_DEFINITIONS INTERFACE_COMPILE_DEFINITIONS COMPILE_OPTIONS)
        get_target_property(value ${target} ${property})
        string(APPEND settings " ${value}")
    endforeach()
    get_target_property(sources ${target} SOURCES)
    get_target_property(source_dir ${target} SOURCE_DIR)
    foreach(source IN LISTS sources)
        if(source MATCHES "[$]<" OR NOT source MATCHES "[.](c|cpp|h)$")
            continue()
        endif()
        foreach(property IN ITEMS COMPILE_DEFINITIONS COMPILE_OPTIONS COMPILE_FLAGS)
            get_source_file_property(value "${source}" TARGET_DIRECTORY ${target} ${property})
            string(APPEND settings " ${value}")
        endforeach()
        get_filename_component(path "${source}" ABSOLUTE BASE_DIR "${source_dir}")
        if(EXISTS "${path}")
            file(STRINGS "${path}" hit REGEX "${_MG_PATH_WORDS}" LIMIT_COUNT 1)
            if(hit)
                set(${out} "${source} uses __FILE__, source_location or assert" PARENT_SCOPE)
                return()
            endif()
        endif()
    endforeach()
    foreach(folder IN ITEMS "${PROJECT_SOURCE_DIR}" "${PROJECT_BINARY_DIR}")
        string(FIND "${settings}" "${folder}" at)
        if(NOT at EQUAL -1)
            set(${out} "a compile definition or option holds ${folder}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

# Runs after the whole project is configured, so it sees every target with its final settings.
function(_mg_share_product_objects main)
    file(GLOB_RECURSE headers "${PROJECT_SOURCE_DIR}/include/*.h" "${PROJECT_SOURCE_DIR}/src/*.h"
                              "${PROJECT_SOURCE_DIR}/tools/*.h")
    foreach(header IN LISTS headers)
        file(STRINGS "${header}" hit REGEX "${_MG_PATH_WORDS}" LIMIT_COUNT 1)
        if(hit)
            message(STATUS "MidiGenesis: shared compiler cache off: ${header} uses __FILE__, source_location or assert")
            return()
        endif()
    endforeach()

    set(folder "${main}/.sccache-shared")
    set(slots "")
    foreach(n RANGE 1 8)
        string(APPEND slots "  \"${main}/.claude/worktrees/slot-${n}\",\n")
    endforeach()
    file(CONFIGURE OUTPUT "${folder}/config.toml" @ONLY CONTENT
"# Written by cmake/MidiGenesisSharedCache.cmake. The server reads it once, when it starts.
basedirs = [
@slots@]

[cache.disk]
dir = \"@folder@/cache\"
size = 42949672960

[cache.disk.preprocessor_cache_mode]
use_preprocessor_cache_mode = false
")
    # The environment wins over the settings file, and msvc_env.cmake sets SCCACHE_DIR, so the values are named here too.
    set(launcher "${CMAKE_COMMAND}" -E env "SCCACHE_CONF=${folder}/config.toml" "SCCACHE_DIR=${folder}/cache"
        "SCCACHE_SERVER_PORT=${MG_SHARED_CACHE_PORT}" SCCACHE_DIRECT=false SCCACHE_IDLE_TIMEOUT=0
        --unset=SCCACHE_BASEDIRS "${MG_SCCACHE_PROGRAM}")

    set(shared 0)
    foreach(dir IN ITEMS src tools)
        _mg_shared_cache_targets("${PROJECT_SOURCE_DIR}/${dir}" targets)
        foreach(target IN LISTS targets)
            get_target_property(type ${target} TYPE)
            if(NOT type MATCHES "LIBRARY|EXECUTABLE" OR type STREQUAL "INTERFACE_LIBRARY")
                continue()
            endif()
            _mg_shared_cache_refusal(${target} why)
            if(why)
                message(STATUS "MidiGenesis: ${target} is not shared between slots: ${why}")
            else()
                set_target_properties(${target} PROPERTIES C_COMPILER_LAUNCHER "${launcher}"
                                                           CXX_COMPILER_LAUNCHER "${launcher}")
                math(EXPR shared "${shared} + 1")
            endif()
        endforeach()
    endforeach()
    message(STATUS "MidiGenesis: shared compiler cache active for ${shared} product targets: ${folder}")
endfunction()

if(MIDIGENESIS_SCCACHE_SHARED AND MG_COMPILER_CACHE_STATUS STREQUAL "active")
    if(PROJECT_SOURCE_DIR MATCHES "^(.+)/[.]claude/worktrees/slot-[1-8]$")
        cmake_language(EVAL CODE "cmake_language(DEFER DIRECTORY [[${CMAKE_SOURCE_DIR}]] CALL _mg_share_product_objects [[${CMAKE_MATCH_1}]])")
    else()
        message(STATUS "MidiGenesis: shared compiler cache off: ${PROJECT_SOURCE_DIR} is not a build slot")
    endif()
endif()
