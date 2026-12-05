# MG-863 (R6-287): independent C++ oracles, part 3 (statistics, ranking, song fit, reference song, math, Euclid,
# xoshiro). Included by tests/oracles/CMakeLists.txt; CMAKE_CURRENT_SOURCE_DIR is tests/. The oracle uses only the C++
# standard library (plus the MG-843 oracle JSON reader) and never links, includes or copies product code
# (governance.oracle_independence). Product data comes from mg_core_tests and midigenesis through the cmake -P drivers.
set(MG_STATS_ORACLE_DIR "${CMAKE_CURRENT_LIST_DIR}")
mg_add_oracle_target(mg_oracle_stats SOURCES
    "${MG_STATS_ORACLE_DIR}/main.cpp"
    "${MG_STATS_ORACLE_DIR}/stats.cpp"
    "${MG_STATS_ORACLE_DIR}/songfit.cpp"
    "${MG_STATS_ORACLE_DIR}/refsong.cpp"
    "${MG_STATS_ORACLE_DIR}/small.cpp"
    "${MG_STATS_ORACLE_DIR}/pyrandom.cpp"
    "${MG_STATS_ORACLE_DIR}/pyfmt.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")

# Case counts, planted defects and reference text of all nine oracles (parity before the Python files were deleted is
# recorded in .autonomy/evidence/MG-863/parity.md).
add_test(NAME governance.r6_oracle_stats_parity COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_stats>" "-DCORE=$<TARGET_FILE:mg_core_tests>" "-DCLI=$<TARGET_FILE:midigenesis>"
    "-DLAB=${PROJECT_SOURCE_DIR}/docs/lab/songs" "-DBUNDLE=${MG_CLI_OUT}/Composition_cli"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/stats_oracle_parity" "-DBASELINE=${MG_STATS_ORACLE_DIR}/parity-baseline.json"
    "-DROOT=${PROJECT_SOURCE_DIR}" -P "${MG_STATS_ORACLE_DIR}/StatsParity.cmake")
set_tests_properties(governance.r6_oracle_stats_parity PROPERTIES TIMEOUT 1200 FIXTURES_REQUIRED cli_bundle
    PASS_REGULAR_EXPRESSION "oracle stats parity: 18/18 cases")
