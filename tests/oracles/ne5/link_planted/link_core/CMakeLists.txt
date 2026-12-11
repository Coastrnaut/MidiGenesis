# ne5.link_check planted project "link_core" (MG-1148, FR-002). Configured by LinkCheck.cmake with
# -DNE5_CHECK=<IndependenceCheck.cmake> -DNE5_ROOT=<source root>; no compiler is needed.
cmake_minimum_required(VERSION 3.25)
project(ne5_link_planted_link_core LANGUAGES NONE)
include("${NE5_CHECK}")
add_library(mg_oracle_ne5_planted INTERFACE)
# Planted: links an INTERFACE stand-in named mg_core; configuration must fail naming mg_core.
add_library(mg_core INTERFACE)
target_link_libraries(mg_oracle_ne5_planted INTERFACE mg_core)
mg_ne5_assert_independent(mg_oracle_ne5_planted ROOT "${NE5_ROOT}")
