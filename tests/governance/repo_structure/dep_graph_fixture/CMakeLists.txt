# MG-1006 (refactor group F05-AC06) dependency-graph fixture: three units; shared.h reaches a.cpp directly and b.cpp through mid.h,
# c.cpp includes neither. Configured, built and asked for its planned rebuild by tests/governance/repo_structure/dep_graph.cmake
# (a copy in the build tree; never added to the main build).
cmake_minimum_required(VERSION 3.25)
project(mg_dep_graph_fixture LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_library(fixlib STATIC a.cpp b.cpp)
add_executable(fixapp c.cpp)
target_link_libraries(fixapp PRIVATE fixlib)
