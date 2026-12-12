# ne5.link_check planted project "include_product" (MG-1148, FR-002). Configured by LinkCheck.cmake with
# -DNE5_CHECK=<IndependenceCheck.cmake> -DNE5_ROOT=<source root>; no compiler is needed.
cmake_minimum_required(VERSION 3.25)
project(ne5_link_planted_include_product LANGUAGES NONE)
include("${NE5_CHECK}")
add_library(mg_oracle_ne5_planted INTERFACE)
# Planted: names the product include folder; configuration must fail naming the directory.
set_property(TARGET mg_oracle_ne5_planted PROPERTY INTERFACE_INCLUDE_DIRECTORIES "${NE5_ROOT}/include")
mg_ne5_assert_independent(mg_oracle_ne5_planted ROOT "${NE5_ROOT}")
