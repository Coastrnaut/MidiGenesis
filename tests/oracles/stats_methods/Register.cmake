# MG-1047 (R8F33), MG-1048, MG-1083j (nine association and effect methods) and MG-1083k (permutation, McNemar power, known groups, half-widths): independent statistics oracle mg_oracle_stats_methods and its contract test. Included by
# tests/oracles/CMakeLists.txt; CMAKE_CURRENT_SOURCE_DIR is tests/. Standard library sources plus the oracle family's own
# JSON reader (metric_family/json.cpp, shared oracle test code); no product link, include directory, compile definition,
# forced include or data file (PROTOCOL.md, FR-020).
set(MG_STATS_METHODS_DIR "${CMAKE_CURRENT_LIST_DIR}")
mg_add_oracle_target(mg_oracle_stats_methods SOURCES
    "${MG_STATS_METHODS_DIR}/main.cpp"
    "${MG_STATS_METHODS_DIR}/out.cpp"
    "${MG_STATS_METHODS_DIR}/paired.cpp"
    "${MG_STATS_METHODS_DIR}/exact.cpp"
    "${MG_STATS_METHODS_DIR}/proportion.cpp"
    "${MG_STATS_METHODS_DIR}/adjust.cpp"
    "${MG_STATS_METHODS_DIR}/pcg32.cpp"
    "${MG_STATS_METHODS_DIR}/bootstrap.cpp"
    "${MG_STATS_METHODS_DIR}/normal.cpp"
    "${MG_STATS_METHODS_DIR}/bca.cpp"
    "${MG_STATS_METHODS_DIR}/icc.cpp"
    "${MG_STATS_METHODS_DIR}/association.cpp"
    "${MG_STATS_METHODS_DIR}/effects.cpp"
    "${MG_STATS_METHODS_DIR}/permutation.cpp"
    "${MG_STATS_METHODS_DIR}/sizing.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")

add_test(NAME oracle.stats_methods_contract COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_stats_methods>" "-DDIR=${MG_STATS_METHODS_DIR}/contract" -DMETHODS=33
    -P "${MG_STATS_METHODS_DIR}/StatsMethodsContract.cmake")
set_tests_properties(oracle.stats_methods_contract PROPERTIES TIMEOUT 300)

# MG-1048 (R8F33-AC05): Monte Carlo bounds on the oracle's own PCG32 stream against the MG-721 exact bootstrap
# distributions, and Monte Carlo equal to exact mode on its own exported draws. Judged by exit code.
add_test(NAME oracle.stats_bootstrap_mc COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_stats_methods>" "-DREFERENCE=${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/reference"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/oracle_stats_bootstrap_mc" -P "${MG_STATS_METHODS_DIR}/StatsBootstrapMc.cmake")
set_tests_properties(oracle.stats_bootstrap_mc PROPERTIES TIMEOUT 600)
