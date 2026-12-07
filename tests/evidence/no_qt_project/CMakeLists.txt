# MG-906: scratch project for governance.r7_evidence_no_qt (no compiler, no Qt; configured by tests/evidence/no_qt.cmake).
#   cmake -S <this dir> -B <scratch> -DMG_CASE=clean|qt|winsock
# A fake mg_evidence link graph (mg_evidence -> mg_evidence_lib -> mg_core, mg_ledger_lib) per case, checked by the real
# guard (cmake/MidiGenesisQtFreeGuard.cmake) as tools/evidence/CMakeLists.txt does at the end of every configure.
cmake_minimum_required(VERSION 3.25)
project(EvidenceQtFreeGuardFixture LANGUAGES NONE)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../../cmake/MidiGenesisQtFreeGuard.cmake")

add_library(Qt6::Core INTERFACE IMPORTED)  # stand-in; the real Qt package is never searched for
add_library(mg_core INTERFACE)
add_library(mg_ledger_lib INTERFACE)
add_library(mg_evidence_lib INTERFACE)
add_library(mg_evidence INTERFACE)
set_property(TARGET mg_evidence PROPERTY LINK_LIBRARIES mg_evidence_lib)
set_property(TARGET mg_evidence_lib PROPERTY INTERFACE_LINK_LIBRARIES mg_core mg_ledger_lib)

if(MG_CASE STREQUAL "clean")
elseif(MG_CASE STREQUAL "qt")
    set_property(TARGET mg_core PROPERTY INTERFACE_LINK_LIBRARIES Qt6::Core)
elseif(MG_CASE STREQUAL "winsock")
    set_property(TARGET mg_ledger_lib PROPERTY INTERFACE_LINK_LIBRARIES ws2_32)
else()
    message(FATAL_ERROR "unknown MG_CASE '${MG_CASE}'")
endif()
mg_assert_qt_free(mg_evidence)
