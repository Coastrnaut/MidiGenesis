# B6: scratch project for the Qt-free core guard (no compiler, no Qt; configured by tests/cmake/qt_free_guard_test.cmake).
#   cmake -S <this dir> -B <scratch> -DMG_CASE=<case>
# Builds a fake mg_core link graph per case and runs the real guard (cmake/MidiGenesisQtFreeGuard.cmake) on it.
cmake_minimum_required(VERSION 3.25)
project(QtFreeGuardFixture LANGUAGES NONE)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../../cmake/MidiGenesisQtFreeGuard.cmake")

# Stand-ins for imported packages (the real Qt package is never searched for).
foreach(qt Core Gui Widgets Network)
    add_library(Qt6::${qt} INTERFACE IMPORTED)
endforeach()
set_property(TARGET Qt6::Widgets PROPERTY INTERFACE_LINK_LIBRARIES Qt6::Gui)
set_property(TARGET Qt6::Gui PROPERTY INTERFACE_LINK_LIBRARIES Qt6::Core)
add_library(Vendor::Plain INTERFACE IMPORTED)
add_library(Vendor::Widgety INTERFACE IMPORTED)
set_property(TARGET Vendor::Widgety PROPERTY INTERFACE_LINK_LIBRARIES Vendor::Plain Qt6::Widgets)

# Fake core graph: mg_core -> mid_a -> mid_b; the case decides what is linked where. LINK_LIBRARIES and
# INTERFACE_LINK_LIBRARIES are set directly so both properties are exercised without a compiler.
add_library(mg_core INTERFACE)
add_library(mid_a INTERFACE)
add_library(mid_b INTERFACE)
set_property(TARGET mg_core PROPERTY LINK_LIBRARIES mid_a Vendor::Plain)
set_property(TARGET mid_a PROPERTY INTERFACE_LINK_LIBRARIES mid_b)

if(MG_CASE STREQUAL "clean")
    set_property(TARGET mid_b PROPERTY LINK_LIBRARIES bcrypt crypt32 "$<$<CONFIG:Debug>:Vendor::Plain>")
elseif(MG_CASE STREQUAL "qt_direct")
    set_property(TARGET mg_core APPEND PROPERTY LINK_LIBRARIES Qt6::Core)
elseif(MG_CASE STREQUAL "qt_transitive")
    set_property(TARGET mid_b PROPERTY LINK_LIBRARIES "$<LINK_ONLY:Qt6::Gui>")
elseif(MG_CASE STREQUAL "qt_via_imported")
    set_property(TARGET mid_b PROPERTY INTERFACE_LINK_LIBRARIES Vendor::Widgety)
elseif(MG_CASE STREQUAL "qt_in_genex")
    add_library(mid_c INTERFACE)
    set_property(TARGET mid_c PROPERTY INTERFACE_LINK_LIBRARIES Vendor::Widgety)
    set_property(TARGET mid_b PROPERTY LINK_LIBRARIES "$<$<CONFIG:Release>:mid_c>")
elseif(MG_CASE STREQUAL "qt_library_file")
    set_property(TARGET mid_b PROPERTY LINK_LIBRARIES "C:/Qt/6.8.0/msvc2022_64/lib/Qt6Core.lib")
elseif(MG_CASE STREQUAL "net_winsock")
    set_property(TARGET mid_b PROPERTY LINK_LIBRARIES ws2_32)
elseif(MG_CASE STREQUAL "net_winhttp")
    set_property(TARGET mid_a APPEND PROPERTY INTERFACE_LINK_LIBRARIES WinHttp.lib)
elseif(MG_CASE STREQUAL "net_qt_network")
    set_property(TARGET mid_b PROPERTY LINK_LIBRARIES Qt6::Network)
else()
    message(FATAL_ERROR "unknown MG_CASE '${MG_CASE}'")
endif()

mg_assert_qt_free(mg_core)
