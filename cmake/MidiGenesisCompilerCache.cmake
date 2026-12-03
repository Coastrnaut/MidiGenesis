# Optional compiler cache (MG-639). Included from the top-level CMakeLists.txt after project() and before any target.
#
# Uses sccache only when it is already installed: find_program() looks on the search path (or MG_SCCACHE_PROGRAM set
# by the developer). The build never downloads, installs or runs it at configure time. The cache is used only through
# CMAKE_<LANG>_COMPILER_LAUNCHER, which CMake implements for the Ninja and Makefile generators only; with the Visual
# Studio generators of the presets and CI the cache is reported but not used (status unsupported-generator).
#
# With MSVC, debug information written to a shared PDB (/Zi) cannot be cached, so while the cache is active the
# configurations that carry debug information (Debug, RelWithDebInfo) use embedded /Z7 debug information unless the
# developer chose CMAKE_MSVC_DEBUG_INFORMATION_FORMAT (CMP0141 is NEW under cmake_minimum_required 3.25). Release has
# no debug information and is unaffected.
#
# MG_COMPILER_CACHE_STATUS (cache, INTERNAL; also a normal variable):
#   disabled               MIDIGENESIS_COMPILER_CACHE=OFF
#   user-launcher          the developer set CMAKE_CXX_COMPILER_LAUNCHER; left as is
#   absent                 no sccache found
#   unsupported-generator  found, but the generator does not support compiler launchers
#   active                 found and used as the C and C++ compiler launcher
#
# Test hook: MG_SCCACHE_NAMES (default sccache) names the program to look for (tests/cmake/compiler_cache_test.cmake).

option(MIDIGENESIS_COMPILER_CACHE "Use an installed sccache as compiler launcher (Ninja/Makefile generators)" ON)

function(mg_configure_compiler_cache)
    if(NOT MG_SCCACHE_NAMES)
        set(MG_SCCACHE_NAMES sccache)
    endif()
    set(detail "")
    if(NOT MIDIGENESIS_COMPILER_CACHE)
        set(status disabled)
    elseif(DEFINED CMAKE_CXX_COMPILER_LAUNCHER AND NOT CMAKE_CXX_COMPILER_LAUNCHER STREQUAL "")
        set(status user-launcher)
        set(detail "${CMAKE_CXX_COMPILER_LAUNCHER}")
    else()
        find_program(MG_SCCACHE_PROGRAM NAMES ${MG_SCCACHE_NAMES} DOC "sccache compiler cache (optional, never downloaded)")
        if(NOT MG_SCCACHE_PROGRAM)
            set(status absent)
        elseif(NOT CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
            set(status unsupported-generator)
            set(detail "${MG_SCCACHE_PROGRAM} found; the ${CMAKE_GENERATOR} generator does not support compiler launchers (use Ninja or a Makefile generator)")
        else()
            set(status active)
            set(detail "${MG_SCCACHE_PROGRAM}")
            set(CMAKE_C_COMPILER_LAUNCHER "${MG_SCCACHE_PROGRAM}" PARENT_SCOPE)
            set(CMAKE_CXX_COMPILER_LAUNCHER "${MG_SCCACHE_PROGRAM}" PARENT_SCOPE)
            if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" AND NOT DEFINED CMAKE_MSVC_DEBUG_INFORMATION_FORMAT)
                set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>" PARENT_SCOPE)
                string(APPEND detail "; Debug/RelWithDebInfo use embedded (/Z7) debug information")
            endif()
        endif()
    endif()
    set(MG_COMPILER_CACHE_STATUS "${status}" PARENT_SCOPE)
    set(MG_COMPILER_CACHE_STATUS "${status}" CACHE INTERNAL "MidiGenesis compiler cache decision (MG-639)" FORCE)
    if(detail)
        message(STATUS "MidiGenesis: compiler cache ${status}: ${detail}")
    else()
        message(STATUS "MidiGenesis: compiler cache ${status}")
    endif()
endfunction()

mg_configure_compiler_cache()
