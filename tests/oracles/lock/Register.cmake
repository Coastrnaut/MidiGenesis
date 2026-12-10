# MG-1102: independent locked-material and edit-cost oracle mg_oracle_lock and its contract test. Included by
# tests/oracles/CMakeLists.txt; CMAKE_CURRENT_SOURCE_DIR is tests/. Standard library sources plus the independent SMF
# reader and note-tuple layer of MG-1037 (tests/oracles/fileformat) and the oracle family's own JSON reader; no product
# link, include directory, compile definition, forced include or data file (PROTOCOL.md, FR-001).
set(MG_LOCK_ORACLE_DIR "${CMAKE_CURRENT_LIST_DIR}")
mg_add_oracle_target(mg_oracle_lock SOURCES
    "${MG_LOCK_ORACLE_DIR}/main.cpp"
    "${MG_LOCK_ORACLE_DIR}/lock.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/smf.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/tuples.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")

add_test(NAME oracle.lock_contract COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_lock>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>"
    "-DTHEORY=$<TARGET_FILE:mg_oracle_theory>" "-DDIR=${MG_LOCK_ORACLE_DIR}/contract"
    "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}/oracles" "-DWORK=${CMAKE_BINARY_DIR}/oracles/lock"
    -P "${MG_LOCK_ORACLE_DIR}/LockContract.cmake")
set_tests_properties(oracle.lock_contract PROPERTIES TIMEOUT 300
    # The regex has no ";" (a CMake list separator would split it into two alternatives); "." stands for it.
    PASS_REGULAR_EXPRESSION "oracle lock contract: 21/21 S-6 groups, G22 1/1, 29/29 planted values rejected, 5/5 mutations caught. product: not run \\(MG-1045\\)")
