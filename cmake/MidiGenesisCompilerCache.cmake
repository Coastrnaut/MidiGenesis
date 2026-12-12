# Optional compiler cache (MG-639; opt-in since the owner's process speed-ups of 2026-12-04). Included from the
# top-level CMakeLists.txt after project() and before any target.
#
# Opt in with MIDIGENESIS_SCCACHE=ON, as a cache variable (-DMIDIGENESIS_SCCACHE=ON) or as an environment variable
# (MIDIGENESIS_SCCACHE=ON when the build tree is first configured). Without the opt-in nothing changes.
# With it, sccache is used only when it is already installed: find_program() looks on the search path (or
# MG_SCCACHE_PROGRAM set by the developer). The build never downloads, installs or runs it at configure time. The cache
# is used only through CMAKE_<LANG>_COMPILER_LAUNCHER, which CMake implements for the Ninja and Makefile generators
# only. With the Visual Studio generators of the presets and CI the cache is reported but not used (status
# unsupported-generator): MSBuild has no compiler launcher, and routing cl.exe through sccache with CLToolExe/CLToolPath
# is deliberately not done, because MSBuild's file tracking (.tlog) would not see the headers read by the sccache server
# process, so a later header change would not rebuild its dependants. Use Ninja for cached builds.
#
# The cache directory is sccache's own setting: the SCCACHE_DIR environment variable, read by sccache at build time.
# Pointing it at one folder (e.g. <main checkout>/.sccache, gitignored) shares one cache across slots and the gate
# worktree. Configure only reports it.
#
# With MSVC, debug information written to a shared PDB (/Zi) cannot be cached, so while the cache is active the
# configurations that carry debug information (Debug, RelWithDebInfo) use embedded /Z7 debug information unless the
# developer chose CMAKE_MSVC_DEBUG_INFORMATION_FORMAT (CMP0141 is NEW under cmake_minimum_required 3.25). Release has
# no debug information and is unaffected.
#
# MG_COMPILER_CACHE_STATUS (cache, INTERNAL; also a normal variable), MG_COMPILER_CACHE_DETAIL (normal variable):
#   not-requested          MIDIGENESIS_SCCACHE is not ON (the default)
#   disabled               MIDIGENESIS_COMPILER_CACHE=OFF (kill switch, wins over the opt-in)
#   user-launcher          the developer set CMAKE_CXX_COMPILER_LAUNCHER; left as is
#   absent                 opted in, but no sccache found
#   unsupported-generator  found, but the generator does not support compiler launchers (Visual Studio)
#   active                 found and used as the C and C++ compiler launcher
#
# Test hook: MG_SCCACHE_NAMES (default sccache) names the program to look for (tests/cmake/compiler_cache_test.cmake,
# tests/cmake/sccache_optin_test.cmake).

option(MIDIGENESIS_COMPILER_CACHE "Allow the opt-in compiler cache (OFF = never use one, even with MIDIGENESIS_SCCACHE)" ON)
if(DEFINED ENV{MIDIGENESIS_SCCACHE} AND NOT "$ENV{MIDIGENESIS_SCCACHE}" STREQUAL "")
    set(_mg_sccache_default "$ENV{MIDIGENESIS_SCCACHE}")
else()
    set(_mg_sccache_default OFF)
endif()
set(MIDIGENESIS_SCCACHE "${_mg_sccache_default}" CACHE BOOL
    "Opt in to an installed sccache as compiler launcher (Ninja/Makefile generators; default from the environment variable MIDIGENESIS_SCCACHE)")
unset(_mg_sccache_default)

function(mg_configure_compiler_cache)
    if(NOT MG_SCCACHE_NAMES)
        set(MG_SCCACHE_NAMES sccache)
    endif()
    if(DEFINED MIDIGENESIS_SCCACHE)
        set(requested "${MIDIGENESIS_SCCACHE}")
    elseif(DEFINED ENV{MIDIGENESIS_SCCACHE})
        set(requested "$ENV{MIDIGENESIS_SCCACHE}")
    else()
        set(requested OFF)
    endif()
    set(detail "")
    if(NOT requested)
        set(status not-requested)
        set(detail "set MIDIGENESIS_SCCACHE=ON to opt in")
    elseif(NOT MIDIGENESIS_COMPILER_CACHE)
        set(status disabled)
    elseif(DEFINED CMAKE_CXX_COMPILER_LAUNCHER AND NOT CMAKE_CXX_COMPILER_LAUNCHER STREQUAL "")
        set(status user-launcher)
        set(detail "${CMAKE_CXX_COMPILER_LAUNCHER}")
    else()
        # HINTS: winget's link folder, for shells started before sccache was installed by hand (lookup only).
        find_program(MG_SCCACHE_PROGRAM NAMES ${MG_SCCACHE_NAMES}
                     HINTS "$ENV{LOCALAPPDATA}/Microsoft/WinGet/Links"
                     DOC "sccache compiler cache (optional, never downloaded)")
        if(NOT MG_SCCACHE_PROGRAM)
            set(status absent)
            set(detail "no sccache on the search path; nothing changed")
        elseif(NOT CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
            set(status unsupported-generator)
            set(detail "${MG_SCCACHE_PROGRAM} found; the ${CMAKE_GENERATOR} generator has no compiler launcher, so sccache needs the Ninja generator (configure from a Developer PowerShell with -G Ninja)")
        else()
            set(status active)
            set(detail "${MG_SCCACHE_PROGRAM}")
            set(CMAKE_C_COMPILER_LAUNCHER "${MG_SCCACHE_PROGRAM}" PARENT_SCOPE)
            set(CMAKE_CXX_COMPILER_LAUNCHER "${MG_SCCACHE_PROGRAM}" PARENT_SCOPE)
            if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" AND NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
                set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>" PARENT_SCOPE)
                string(APPEND detail "; Debug/RelWithDebInfo use embedded (/Z7) debug information")
            endif()
            if(DEFINED ENV{SCCACHE_DIR} AND NOT "$ENV{SCCACHE_DIR}" STREQUAL "")
                string(APPEND detail "; cache directory SCCACHE_DIR=$ENV{SCCACHE_DIR}")
            else()
                string(APPEND detail "; SCCACHE_DIR not set (sccache default directory)")
            endif()
        endif()
    endif()
    set(MG_COMPILER_CACHE_STATUS "${status}" PARENT_SCOPE)
    set(MG_COMPILER_CACHE_DETAIL "${detail}" PARENT_SCOPE)
    set(MG_COMPILER_CACHE_STATUS "${status}" CACHE INTERNAL "MidiGenesis compiler cache decision (MG-639)" FORCE)
    if(detail)
        message(STATUS "MidiGenesis: compiler cache ${status}: ${detail}")
    else()
        message(STATUS "MidiGenesis: compiler cache ${status}")
    endif()
endfunction()

mg_configure_compiler_cache()

include("${CMAKE_CURRENT_LIST_DIR}/MidiGenesisSharedCache.cmake")
