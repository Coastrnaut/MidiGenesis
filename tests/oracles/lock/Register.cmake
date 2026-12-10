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

# Product leg (S-3, T021): MG-1045's `mg_evidence kit check` is run on the same cases when the tool is built; the
# oracle target above still links and includes no product code (governance.oracle_independence), the product is
# only run as a separate process by the test script.
set(MG_LOCK_PRODUCT "")
if(TARGET mg_evidence)
    set(MG_LOCK_PRODUCT "-DPRODUCT=$<TARGET_FILE:mg_evidence>")
endif()
add_test(NAME oracle.lock_contract COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_lock>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>" ${MG_LOCK_PRODUCT}
    "-DTHEORY=$<TARGET_FILE:mg_oracle_theory>" "-DDIR=${MG_LOCK_ORACLE_DIR}/contract"
    "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}/oracles" "-DWORK=${CMAKE_BINARY_DIR}/oracles/lock"
    -P "${MG_LOCK_ORACLE_DIR}/LockContract.cmake")
# Judged by exit code: LockContract.cmake ends with FATAL_ERROR on any failed case, accepted planted value, uncaught
# defect switch, group count other than 21 or unclassified product disagreement (no pass pattern, so
# governance.r6_test_honesty needs no entry).
set_tests_properties(oracle.lock_contract PROPERTIES TIMEOUT 300)
