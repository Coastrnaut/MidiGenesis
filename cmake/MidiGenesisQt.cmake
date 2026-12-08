# Qt 6 discovery (MG-002). Order of precedence, none of which is a committed personal path:
#   1. CMAKE_PREFIX_PATH / Qt6_DIR supplied by the developer (user preset or command line)
#   2. QTDIR or MIDIGENESIS_QT_DIR environment variable
#   3. The Qt online installer's default root (<SystemDrive>/Qt/6.x.y/msvc20xx_64), highest version wins
# The found Qt must be an MSVC x64 build; MinGW or 32-bit kits are refused (ABI mismatch, MG-003).

set(MG_QT_COMPONENTS Core Gui Widgets Network Multimedia Sql Test Concurrent)

find_package(Qt6 6.5 QUIET COMPONENTS ${MG_QT_COMPONENTS})

if(NOT Qt6_FOUND)
    set(_mg_qt_hints "")
    foreach(_env QTDIR MIDIGENESIS_QT_DIR)
        if(DEFINED ENV{${_env}})
            list(APPEND _mg_qt_hints "$ENV{${_env}}")
        endif()
    endforeach()
    if(WIN32)
        set(_drive "$ENV{SystemDrive}")
        if(NOT _drive)
            set(_drive "C:")
        endif()
        file(GLOB _mg_qt_kits LIST_DIRECTORIES true "${_drive}/Qt/6.*/msvc20*_64")
        list(SORT _mg_qt_kits COMPARE NATURAL ORDER DESCENDING)
        list(APPEND _mg_qt_hints ${_mg_qt_kits})
    endif()
    foreach(_hint IN LISTS _mg_qt_hints)
        if(EXISTS "${_hint}/lib/cmake/Qt6/Qt6Config.cmake")
            message(STATUS "MidiGenesis: discovered Qt kit ${_hint}")
            list(PREPEND CMAKE_PREFIX_PATH "${_hint}")
            break()
        endif()
    endforeach()
    find_package(Qt6 6.5 COMPONENTS ${MG_QT_COMPONENTS})
endif()

if(NOT Qt6_FOUND)
    message(FATAL_ERROR
        "Qt 6 (MSVC x64) not found. Install Qt 6.5+ for MSVC x64 with Multimedia, or pass "
        "-DCMAKE_PREFIX_PATH=<qt>/msvc20xx_64 via CMakeUserPresets.json, or configure with "
        "-DMIDIGENESIS_BUILD_QT=OFF for the Qt-free core only.")
endif()

get_filename_component(MG_QT_PREFIX "${Qt6_DIR}/../../.." ABSOLUTE)
if(MSVC)
    include(MidiGenesisAbiCheck)
    mg_check_qt_abi("${MG_QT_PREFIX}" "${Qt6_VERSION}" _mg_abi)
    if(_mg_abi MATCHES "^FAIL:(.*)")
        message(FATAL_ERROR "Refusing Qt kit: ${CMAKE_MATCH_1}")
    elseif(_mg_abi MATCHES "^WARN:(.*)")
        message(WARNING "${CMAKE_MATCH_1}")
    endif()
endif()
set(MG_QT_BIN_DIR "${MG_QT_PREFIX}/bin" CACHE INTERNAL "Qt runtime directory for tests")
message(STATUS "MidiGenesis: using Qt ${Qt6_VERSION} at ${MG_QT_PREFIX}")
qt_standard_project_setup()
# On Windows qt_standard_project_setup() sets CMAKE_RUNTIME_OUTPUT_DIRECTORY to this (top-level) binary directory, so
# every executable of the Qt build lands in one <build>/<config> folder beside the Qt DLLs. The experiment pipeline, the
# evidence tool, the gate and the slot scripts rely on that one folder (the bin root). Qt sets nothing on Linux or
# macOS, where each target stayed in its own folder (src/Release, src/cli_ws/Release, tools/ledger/Release, ...), so
# the same layout is set there too (fix round F1). Windows is unchanged: this branch never runs there.
if(NOT WIN32 AND NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
endif()
