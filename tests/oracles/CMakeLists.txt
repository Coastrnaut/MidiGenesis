# Per-area test list: oracles (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-623: parity with the research lab prototype docs/lab/songs/fit.py on the eight lab songs (read-only) and the
# 160-bar probe section-contrast confidence; writes only under the build tree.
if(Python3_FOUND)
    add_test(NAME oracle.song_fit COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/oracles/song_fit_oracle.py"
             --cli "$<TARGET_FILE:midigenesis>" --lab "${PROJECT_SOURCE_DIR}/docs/lab/songs" --work "${CMAKE_CURRENT_BINARY_DIR}/song_fit_oracle")
    set_tests_properties(oracle.song_fit PROPERTIES PASS_REGULAR_EXPRESSION "song_fit_oracle: OK" TIMEOUT 600)
endif()

# MG-843 (R6-267): independent C++ oracles. Oracle targets use only the C++ standard library and never link, include or
# copy product code; cmake/MidiGenesisOracles.cmake writes the build-generated target lists that
# governance.oracle_independence checks (the `planted` list holds two never-built targets that break the rule on purpose).
include(MidiGenesisOracles)
mg_add_oracle_target(mg_oracle_metric_family SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/checks.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/families.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/wav.cpp")
mg_add_oracle_target(mg_oracle_planted_link LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/planted_oracle.cpp")
target_link_libraries(mg_oracle_planted_link PRIVATE mg_core)
mg_add_oracle_target(mg_oracle_planted_include LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/include_case/planted_include.cpp")
target_include_directories(mg_oracle_planted_include PRIVATE "${PROJECT_SOURCE_DIR}/include")

add_test(NAME governance.oracle_independence COMMAND ${CMAKE_COMMAND}
    "-DCHECK=${PROJECT_SOURCE_DIR}/cmake/OracleIndependence.cmake"
    "-DREAL=${CMAKE_BINARY_DIR}/oracles/oracles.targets"
    "-DPLANTED=${CMAKE_BINARY_DIR}/oracles/planted.targets"
    "-DROOT=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/oracle_independence"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/oracles/OracleIndependenceTest.cmake")
set_tests_properties(governance.oracle_independence PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "oracle independence test: real list clean, 3/3 planted cases detected")

add_test(NAME governance.r6_oracle_metric_family_parity COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_metric_family>" "-DTOOL=$<TARGET_FILE:mg_core_tests>" -DPROGRAM=metric_tool
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/metric_family_oracle_parity" -DMODE=parity
    "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/parity-baseline.json"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/MetricFamilyOracle.cmake")
set_tests_properties(governance.r6_oracle_metric_family_parity PROPERTIES TIMEOUT 900
    PASS_REGULAR_EXPRESSION "oracle metric family parity: 5/5 cases")

# MG-258+ (C++ since MG-843): independent recomputation of the round-2 metric families from the product's dumped
# fixture data. No Python: the driver runs metric_tool with execute_process and the C++ oracle compares.
add_test(NAME oracle.metric_families COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_metric_family>" "-DTOOL=$<TARGET_FILE:mg_core_tests>" -DPROGRAM=metric_tool
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/metric_family_oracle" -DMODE=run
    -P "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/MetricFamilyOracle.cmake")
set_tests_properties(oracle.metric_families PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "fixtures, 0 mismatches")

# MG-863 (R6-287): statistics, ranking and small oracles in C++ (target mg_oracle_stats and its tests).
include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/stats/Register.cmake")
