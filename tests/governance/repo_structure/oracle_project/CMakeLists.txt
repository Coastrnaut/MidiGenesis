# Disposable oracle fixture project for governance.r8_oracle_isolation (MG-1004, R8F03-AC05). Configured only (never
# built) by tests/governance/repo_structure/oracle_isolation.cmake into the build tree. It uses the repository's own oracle
# registration helper (cmake/MidiGenesisOracles.cmake) and plants one contaminated target per way an oracle can lose
# its independence, plus one clean target. Each planted source sits in its own folder, because the independence check
# also scans every header and source beside an oracle's sources.
#   -DMG_REPO=<repository root>
cmake_minimum_required(VERSION 3.25)
project(mg_oracle_isolation_fixture LANGUAGES CXX)
list(APPEND CMAKE_MODULE_PATH "${MG_REPO}/cmake")
include(MidiGenesisOracles)

# a stand-in for the product library (the check refuses any mg_* link item)
add_library(mg_core INTERFACE)

# 1. product link
mg_add_oracle_target(planted_link LIST planted EXCLUDE_FROM_ALL SOURCES link/oracle.cpp)
target_link_libraries(planted_link PRIVATE mg_core)
# 2. product include folder (a folder that provides midigenesis/ headers)
mg_add_oracle_target(planted_include LIST planted EXCLUDE_FROM_ALL SOURCES include_dir/oracle.cpp)
target_include_directories(planted_include PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include_dir/api")
# 3. a shared product utility carrying a critical algorithm or constant (a src/ header)
mg_add_oracle_target(planted_utility LIST planted EXCLUDE_FROM_ALL SOURCES utility/oracle.cpp)
# 4. clean: standard library only
mg_add_oracle_target(clean_oracle LIST clean EXCLUDE_FROM_ALL SOURCES clean/oracle.cpp)
