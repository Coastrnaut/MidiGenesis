# ne5.link_check planted project "clean" (MG-1148, FR-002). Configured by LinkCheck.cmake with
# -DNE5_CHECK=<IndependenceCheck.cmake> -DNE5_ROOT=<source root>; no compiler is needed.
cmake_minimum_required(VERSION 3.25)
project(ne5_link_planted_clean LANGUAGES NONE)
include("${NE5_CHECK}")
add_library(mg_oracle_ne5_planted INTERFACE)
# Clean: an INTERFACE target with no product link or include directory; configuration must succeed.
mg_ne5_assert_independent(mg_oracle_ne5_planted ROOT "${NE5_ROOT}")
