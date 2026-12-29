# MG-863 (R6-287): independent C++ oracles, part 3 (statistics, ranking, song fit, reference song, math, Euclid,
# xoshiro). Included by tests/oracles/CMakeLists.txt; CMAKE_CURRENT_SOURCE_DIR is tests/. The oracle uses only the C++
# standard library (plus the MG-843 oracle JSON reader) and never links, includes or copies product code
# (governance.oracle_independence). Product data comes from mg_core_tests and midigenesis through the cmake -P drivers.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/x1_inputs.cmake")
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
    "-DLAB=${PROJECT_SOURCE_DIR}/${x1_dir_songs}" "-DBUNDLE=${MG_CLI_OUT}/Composition_cli"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/stats_oracle_parity" "-DBASELINE=${MG_STATS_ORACLE_DIR}/parity-baseline.json"
    "-DROOT=${PROJECT_SOURCE_DIR}" -P "${MG_STATS_ORACLE_DIR}/StatsParity.cmake")
set_tests_properties(governance.r6_oracle_stats_parity PROPERTIES TIMEOUT 1200 FIXTURES_REQUIRED cli_bundle
    PASS_REGULAR_EXPRESSION "oracle stats parity: 18/18 cases")

# mg_oracle_stats_check(<test> <kind> <product program> [<sub-program>]): plan, product steps and check through the driver.
function(mg_oracle_stats_check test kind tool)
    set(program "")
    if(ARGC GREATER 3)
        set(program "-DPROGRAM=${ARGV3}")
    endif()
    add_test(NAME ${test} COMMAND ${CMAKE_COMMAND} "-DORACLE=$<TARGET_FILE:mg_oracle_stats>" -DKIND=${kind} "-DTOOL=${tool}" ${program}
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/stats_oracle_${kind}" -P "${MG_STATS_ORACLE_DIR}/StatsOracle.cmake")
endfunction()

# MG-273: independent recomputation of calibration quantiles, bands and held-out coverage.
mg_oracle_stats_check(oracle.metric_calibration calibration "$<TARGET_FILE:mg_core_tests>" metric_tool)
set_tests_properties(oracle.metric_calibration PROPERTIES PASS_REGULAR_EXPRESSION "targets, 0 mismatches" TIMEOUT 600)
# MG-274: brute-force Pareto dominance and front oracle on synthetic objective vectors.
mg_oracle_stats_check(oracle.multiobjective_ranking ranking "$<TARGET_FILE:mg_core_tests>" metric_tool)
set_tests_properties(oracle.multiobjective_ranking PROPERTIES PASS_REGULAR_EXPRESSION "policies, 0 mismatches")
# MG-285: brute-force signed-rank enumeration and Holm oracle on constructed differences (no ratings).
mg_oracle_stats_check(oracle.study_statistics study "$<TARGET_FILE:mg_core_tests>" study_tool)
set_tests_properties(oracle.study_statistics PROPERTIES PASS_REGULAR_EXPRESSION "cases, 0 mismatches")
# MG-287: independent Spearman, Kendall tau-b and Krippendorff alpha oracle on constructed data (no ratings).
mg_oracle_stats_check(oracle.validity_statistics validity "$<TARGET_FILE:mg_core_tests>" validity_tool)
set_tests_properties(oracle.validity_statistics PROPERTIES PASS_REGULAR_EXPRESSION "cases, 0 mismatches")

# MG-623: melody-chord fit of the eight lab songs (read-only) against the lab fit definition, and the 160-bar probe's
# section-contrast confidence; writes only under the build tree.
add_test(NAME oracle.song_fit COMMAND ${CMAKE_COMMAND} "-DORACLE=$<TARGET_FILE:mg_oracle_stats>" -DKIND=song-fit
    "-DTOOL=$<TARGET_FILE:midigenesis>" "-DLAB=${PROJECT_SOURCE_DIR}/${x1_dir_songs}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/song_fit_oracle"
    -P "${MG_STATS_ORACLE_DIR}/StatsOracle.cmake")
set_tests_properties(oracle.song_fit PROPERTIES PASS_REGULAR_EXPRESSION "song_fit_oracle: OK" TIMEOUT 600)
# MG-127: end-to-end reference song (128 BPM, D minor, 4/4, 160 bars, seven roles) from the CLI bundle.
add_test(NAME e2e.reference_song COMMAND mg_oracle_stats reference-song "${MG_CLI_OUT}/Composition_cli")
set_tests_properties(e2e.reference_song PROPERTIES FIXTURES_REQUIRED cli_bundle)
# MG-127, SC-001: the same check fails on a copy with a wrong bar count.
add_test(NAME e2e.reference_song_planted COMMAND ${CMAKE_COMMAND} "-DORACLE=$<TARGET_FILE:mg_oracle_stats>"
    "-DBUNDLE=${MG_CLI_OUT}/Composition_cli" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/reference_song_planted"
    -P "${MG_STATS_ORACLE_DIR}/ReferenceSongPlanted.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(e2e.reference_song_planted PROPERTIES FIXTURES_REQUIRED cli_bundle TIMEOUT 120)
# MG-019: SplitMix64 seeding plus xoshiro256** reference stream (seed 0).
add_test(NAME oracle.rng_reference COMMAND mg_oracle_stats xoshiro 0)
set_tests_properties(oracle.rng_reference PROPERTIES PASS_REGULAR_EXPRESSION "^0x99ec5f36cb75f2b4 ")
