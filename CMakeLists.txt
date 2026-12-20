cmake_minimum_required(VERSION 3.25)

# MG-841: `cmake --workflow --preset gate` configures this file as a small driver project (no compiler
# languages) whose CTest tests run the gate steps through cmake/gate.cmake. It must stay before project() so the
# driver never searches for a compiler.
if(MIDIGENESIS_GATE_DRIVER)
    project(MidiGenesisGate LANGUAGES NONE)
    enable_testing()
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/gate.cmake")
    gate_driver_register()
    return()
endif()

project(MidiGenesis
    VERSION 0.1.0
    DESCRIPTION "Local-first algorithmic multitrack MIDI composition engine"
    LANGUAGES CXX)

# Platforms (CLAUDE.md, owner amendments 2026-12-06 and 2026-12-07, constitution 2.3.0 Principle I): native Windows x64
# MSVC is the primary platform and the only one for runs of record; Linux x64 with GCC or Clang (MG-983 presets
# linux-gcc*, linux-clang*) and macOS arm64 with AppleClang (presets macos-appleclang*) are development platforms.
# MinGW is refused. Other toolchains are unsupported portability experiments (MG-132).
if(MINGW)
    message(FATAL_ERROR "MidiGenesis does not build with MinGW: use MSVC x64 on Windows (windows-msvc presets) "
                        "or GCC/Clang on Linux x64 (linux-gcc or linux-clang presets).")
endif()
if(NOT (WIN32 AND MSVC) AND NOT (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
   AND NOT (APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$" AND (CMAKE_OSX_ARCHITECTURES STREQUAL "arm64"
            OR (NOT CMAKE_OSX_ARCHITECTURES AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64"))))
    message(WARNING "MidiGenesis builds natively on Windows x64 MSVC (primary, the only platform for runs of record), "
                    "and on Linux x64 GCC/Clang and macOS arm64 AppleClang (development platforms). Other toolchains "
                    "are unsupported portability experiments (MG-132).")
endif()
if(MSVC AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "MidiGenesis requires an x64 MSVC toolchain (got 32-bit).")
endif()
# Off Windows the agent, gate and test scripts end with cmake_language(EXIT <code>)
# (CMake 3.29+): the build token's try mode (2), the MusicXML schema skip (77) and the gate's step codes depend on the
# real code, and below 3.29 every non-zero code would become 1. Windows keeps the 3.25 minimum (guarded fallbacks).
# Nothing is downloaded: the person installs a newer CMake.
if(NOT WIN32 AND CMAKE_VERSION VERSION_LESS 3.29)
    message(FATAL_ERROR "Builds off Windows (Linux, macOS) need CMake 3.29 or newer (found ${CMAKE_VERSION}; the agent, gate and test "
                        "scripts use cmake_language(EXIT)). Ubuntu 24.04's apt CMake is 3.28: install a newer CMake "
                        "yourself (Kitware APT repository or the official release).")
endif()
# Chore 2026-12-08: a build cache with empty default MSVC flags (first configured outside the developer environment)
# builds an unoptimised "Release": research.r6_e15_entry_1..4 then overflowed the stack (0xC00000FD) in the toolsafety
# fuzz oracle's 2000-level nesting case in two slot Ninja trees while every correctly configured tree passed. The same
# check as cmake/msvc_flags_guard.cmake, here at every configure, so a plain `cmake --preset ...` re-run refuses such a
# cache too (agent_slot.cmake and gate.cmake check only the configures they run).
if(MSVC AND (CMAKE_BUILD_TYPE STREQUAL "Release" OR "Release" IN_LIST CMAKE_CONFIGURATION_TYPES))
    if(NOT " ${CMAKE_CXX_FLAGS_RELEASE} " MATCHES "[ \t][/-]O2[ \t]" OR NOT " ${CMAKE_CXX_FLAGS} " MATCHES "[ \t][/-]EHsc[ \t]")
        message(FATAL_ERROR "The build cache in ${CMAKE_BINARY_DIR} has empty or incomplete default MSVC flags "
                            "(CMAKE_CXX_FLAGS_RELEASE '${CMAKE_CXX_FLAGS_RELEASE}', CMAKE_CXX_FLAGS '${CMAKE_CXX_FLAGS}'): "
                            "the Release build would be unoptimised. Delete ${CMAKE_BINARY_DIR}/CMakeCache.txt and configure "
                            "again through `cmake -P cmake/msvc_env.cmake -- cmake --preset <preset>`.")
    endif()
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(MIDIGENESIS_BUILD_QT "Build Qt-based targets (studio, AI client, storage, audio playback, QtTest suites)" ON)
option(MIDIGENESIS_BUILD_TESTS "Build tests" ON)
option(MIDIGENESIS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
# MG-2769: GCC and Clang warnings of the core library (mg_core, its units, mg_platform) as errors while the option above
# is OFF. The Linux presets turn it on; their tests and tools still warn. No effect with MSVC.
option(MIDIGENESIS_CORE_WARNINGS_AS_ERRORS "Treat GCC and Clang warnings in the core library as errors" OFF)
# MG-1012: trim the source and binary roots from compiled binaries (byte-equal release manifests across build folders).
# OFF by default so default builds stay byte-identical; the manual windows-ci repro job turns it on.
option(MIDIGENESIS_REPRODUCIBLE_PATHS "Trim source and binary root paths from compiled binaries (repro builds)" OFF)
# MG-1013 (F27-C): the development tools (mg_repo_check, mg_ledger, mg_job_run, mg_musicxml_xsd) build without the
# test tree, and the research tools (mg_evidence_lib, mg_evidence, mg_evidence_poll) have their own switch. Both default
# ON, so a default configure has the same targets as before. The tests use both, so they refuse a configure without them.
option(MIDIGENESIS_BUILD_TOOLS "Build the development tools (mg_repo_check, mg_ledger, mg_job_run, mg_musicxml_xsd)" ON)
option(MIDIGENESIS_BUILD_RESEARCH_TOOLS "Build the research tools (mg_evidence, mg_evidence_poll); needs MIDIGENESIS_BUILD_TOOLS" ON)
# MG-1081: the paid-run client mg_real_run (the real_validation commands) is its own executable beside the test
# runners, never a test program; OFF leaves it out. Effective only with MIDIGENESIS_BUILD_TESTS and MIDIGENESIS_BUILD_QT.
option(MIDIGENESIS_BUILD_REAL_RUN "Build the paid-run client mg_real_run (never a test)" ON)
if(MIDIGENESIS_BUILD_TESTS AND NOT MIDIGENESIS_BUILD_TOOLS)
    message(FATAL_ERROR "MIDIGENESIS_BUILD_TESTS needs MIDIGENESIS_BUILD_TOOLS: the tests register mg_repo_check checks and "
                        "run mg_ledger. Turn MIDIGENESIS_BUILD_TESTS OFF or MIDIGENESIS_BUILD_TOOLS ON.")
endif()
if(MIDIGENESIS_BUILD_TESTS AND NOT MIDIGENESIS_BUILD_RESEARCH_TOOLS)
    message(FATAL_ERROR "MIDIGENESIS_BUILD_TESTS needs MIDIGENESIS_BUILD_RESEARCH_TOOLS: the tests run mg_evidence. "
                        "Turn MIDIGENESIS_BUILD_TESTS OFF or MIDIGENESIS_BUILD_RESEARCH_TOOLS ON.")
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(MidiGenesisCompilerFlags)
include(MidiGenesisCompilerCache)
include(MidiGenesisRepoCheck)

if(MIDIGENESIS_BUILD_QT)
    include(MidiGenesisQt)
endif()

if(MIDIGENESIS_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(src)
add_executable(sample_extension plugins/sample_extension/sample_extension.cpp)
mg_apply_flags(sample_extension)

# MG-836: development tools (mg_repo_check), never installed; tests register checks with mg_add_repo_check.
# MG-1013: built whenever MIDIGENESIS_BUILD_TOOLS is ON, with or without the tests (same position as before).
if(MIDIGENESIS_BUILD_TOOLS)
    add_subdirectory(tools)
endif()
if(MIDIGENESIS_BUILD_TESTS)
    add_subdirectory(tests)
    # MAC-RUN-017 (2026-12-08): the thin run_experiment.py and studio.py (MG-963/964) find mg_evidence through
    # MG_EVIDENCE, else a fixed list of preset folders that misses macOS (macos-appleclang, build/ci). Every test gets
    # the mg_evidence of the build under test, so no platform or preset depends on that list and no stale tree is
    # picked up. A test that sets MG_EVIDENCE itself keeps its own value. The scripts are not changed.
    # MG-769 amendment 001 (FZ-02 safeguard 2): every test also gets PYTHONDONTWRITEBYTECODE=1, as every Python child of
    # mg_evidence does, so a Python oracle run on a planted root leaves no __pycache__ that a registered run refuses.
    if(TARGET mg_evidence AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)  # DIRECTORY form of the test properties
        function(_mg_tests_set_evidence dir)
            get_property(_tests DIRECTORY "${dir}" PROPERTY TESTS)
            foreach(_t IN LISTS _tests)
                get_test_property(${_t} ENVIRONMENT DIRECTORY "${dir}" _env)
                if(NOT _env MATCHES "MG_EVIDENCE=")
                    set_property(TEST ${_t} DIRECTORY "${dir}" APPEND PROPERTY ENVIRONMENT "MG_EVIDENCE=$<TARGET_FILE:mg_evidence>")
                endif()
                if(NOT _env MATCHES "PYTHONDONTWRITEBYTECODE=")
                    set_property(TEST ${_t} DIRECTORY "${dir}" APPEND PROPERTY ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")
                endif()
            endforeach()
            get_property(_subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
            foreach(_s IN LISTS _subs)
                _mg_tests_set_evidence("${_s}")
            endforeach()
        endfunction()
        _mg_tests_set_evidence("${CMAKE_CURRENT_SOURCE_DIR}/tests")
        _mg_tests_set_evidence("${CMAKE_CURRENT_SOURCE_DIR}/tools")
    endif()
endif()

# MG-3774: no live model call from any test. Every registered test, in every directory, runs with MG_NO_LIVE_CALLS=1, so
# the Claude Code program, the Claude API, compatible HTTPS and a local LM Studio server are refused unless the target
# is a planted stand-in (the test runners carry the planted marker; mock servers register their loopback port).
# Deferred to the end of the top-level configure, so it sees every test (late includes and deferred registrations
# too), and appended last, so it wins over an earlier value. governance.no_live_calls_env checks the configured list.
if(MIDIGENESIS_BUILD_TESTS)
    if(CMAKE_VERSION VERSION_LESS 3.28)
        message(FATAL_ERROR "MG-3774: the tests need CMake 3.28 or newer (MG_NO_LIVE_CALLS=1 is set on every test with the "
                            "DIRECTORY form of set_property); this is ${CMAKE_VERSION}")
    endif()
    function(_mg_tests_no_live_calls dir)
        get_property(_tests DIRECTORY "${dir}" PROPERTY TESTS)
        foreach(_t IN LISTS _tests)
            set_property(TEST ${_t} DIRECTORY "${dir}" APPEND PROPERTY ENVIRONMENT "MG_NO_LIVE_CALLS=1")
        endforeach()
        get_property(_subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
        foreach(_s IN LISTS _subs)
            _mg_tests_no_live_calls("${_s}")
        endforeach()
    endfunction()
    function(_mg_tests_no_live_calls_all)
        _mg_tests_no_live_calls("${CMAKE_SOURCE_DIR}")
    endfunction()
    cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mg_tests_no_live_calls_all)
endif()

include(MidiGenesisInstall)

# MG-639: no Qt code generation (AUTOGEN helper projects) for targets that link no Qt.
if(MIDIGENESIS_BUILD_QT)
    include(MidiGenesisAutogen)
    mg_disable_autogen_without_qt()
endif()
