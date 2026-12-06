# Guard against a build cache with empty default MSVC flags (lead chore 2026-12-06).
#
# A configure run outside the MSVC developer environment once produced a "Release" cache whose CMAKE_CXX_FLAGS_RELEASE
# had no /O2 and whose CMAKE_CXX_FLAGS had no /EHsc (slot-8): the build was unoptimised and its tests hit stack overflows
# and timeouts. After every configure, cmake/agent_slot.cmake and the configure steps of cmake/gate.cmake call
# mg_msvc_flags_problem() on the new cache and stop with a clear message instead of building from it.
#
#   include(cmake/msvc_flags_guard.cmake)
#   mg_msvc_flags_problem("<build dir>" problem)   # problem: "" when the cache is fine, else the message
#   cmake -DBUILD_DIR=<build dir> -P cmake/msvc_flags_guard.cmake   # the same check from the command line (exit 1)
#
# The check applies to caches with the CXX language enabled (a CMAKE_CXX_FLAGS entry); a NONE-language cache (the slot
# and gate test fixtures) has none and passes. It reads flags only: it never pins or checks a toolset or compiler
# version. MidiGenesis builds with MSVC only (CLAUDE.md), so both flags are required whenever CXX is enabled.
# Portable rule: standard CMake only; no shell, no process launch, no network.
cmake_minimum_required(VERSION 3.25)

# _mg_cache_value(<cache file> <name> <out> <out_found>)
function(_mg_cache_value cache name out found)
    file(STRINGS "${cache}" lines REGEX "^${name}:[A-Za-z_]+=")
    if(lines)
        list(GET lines 0 line)
        string(REGEX REPLACE "^${name}:[A-Za-z_]+=" "" v "${line}")
        set(${out} "${v}" PARENT_SCOPE)
        set(${found} ON PARENT_SCOPE)
    else()
        set(${out} "" PARENT_SCOPE)
        set(${found} OFF PARENT_SCOPE)
    endif()
endfunction()

# _mg_has_flag(<flags> <flag without prefix> <out>): /X or -X as a whole word, case-sensitive like cl.
function(_mg_has_flag flags flag out)
    if(" ${flags} " MATCHES "[ \t][/-]${flag}[ \t]")
        set(${out} ON PARENT_SCOPE)
    else()
        set(${out} OFF PARENT_SCOPE)
    endif()
endfunction()

function(mg_msvc_flags_problem build_dir out)
    set(cache "${build_dir}/CMakeCache.txt")
    if(NOT EXISTS "${cache}")
        set(${out} "no CMakeCache.txt in ${build_dir}: the configure step wrote no build cache" PARENT_SCOPE)
        return()
    endif()
    _mg_cache_value("${cache}" CMAKE_CXX_FLAGS cxx has_cxx)
    if(NOT has_cxx)
        set(${out} "" PARENT_SCOPE)  # CXX not enabled (NONE-language fixture): nothing to check
        return()
    endif()
    _mg_cache_value("${cache}" CMAKE_CXX_FLAGS_RELEASE rel has_rel)
    set(missing "")
    _mg_has_flag("${rel}" "O2" ok)
    if(NOT ok)
        list(APPEND missing "CMAKE_CXX_FLAGS_RELEASE lacks /O2 (it is '${rel}')")
    endif()
    _mg_has_flag("${cxx}" "EHsc" ok)
    if(NOT ok)
        list(APPEND missing "CMAKE_CXX_FLAGS lacks /EHsc (it is '${cxx}')")
    endif()
    if(missing)
        list(JOIN missing "; " m)
        string(CONCAT msg "the build cache in ${build_dir} has empty or incomplete default MSVC flags: ${m}. This "
               "happens when CMake configures outside the MSVC developer environment and would give an unoptimised "
               "Release build. Delete ${build_dir}/CMakeCache.txt and configure again through "
               "`cmake -P cmake/msvc_env.cmake -- cmake --preset <preset>`.")
        set(${out} "${msg}" PARENT_SCOPE)
    else()
        set(${out} "" PARENT_SCOPE)
    endif()
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
        message(FATAL_ERROR "msvc_flags_guard: give -DBUILD_DIR=<build dir>")
    endif()
    mg_msvc_flags_problem("${BUILD_DIR}" _mg_problem)
    if(_mg_problem)
        message(FATAL_ERROR "msvc_flags_guard: ${_mg_problem}")
    endif()
    message("msvc_flags_guard: ${BUILD_DIR}: default MSVC flags present (or CXX not enabled)")
endif()
