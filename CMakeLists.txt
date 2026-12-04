cmake_minimum_required(VERSION 3.25)

project(MidiGenesis
    VERSION 0.1.0
    DESCRIPTION "Local-first algorithmic multitrack MIDI composition engine"
    LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC)
    message(WARNING "MidiGenesis release target is native Windows x64 MSVC. "
                    "Other toolchains are unsupported portability experiments (MG-132).")
endif()
if(MSVC AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "MidiGenesis requires an x64 MSVC toolchain (got 32-bit).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(MIDIGENESIS_BUILD_QT "Build Qt-based targets (studio, AI client, storage, audio playback, QtTest suites)" ON)
option(MIDIGENESIS_BUILD_TESTS "Build tests" ON)
option(MIDIGENESIS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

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

if(MIDIGENESIS_BUILD_TESTS)
    # MG-836: development tools (mg_repo_check), never installed; tests register checks with mg_add_repo_check.
    add_subdirectory(tools)
    add_subdirectory(tests)
endif()

include(MidiGenesisInstall)

# MG-639: no Qt code generation (AUTOGEN helper projects) for targets that link no Qt.
if(MIDIGENESIS_BUILD_QT)
    include(MidiGenesisAutogen)
    mg_disable_autogen_without_qt()
endif()
