# MG-1049 (R8F34): independent theory oracle mg_oracle_theory and its contract test. Included by
# tests/oracles/CMakeLists.txt; CMAKE_CURRENT_SOURCE_DIR is tests/. Standard library sources plus the oracle family's own
# JSON reader (metric_family/json.cpp, shared oracle test code); no product link, include directory, compile definition,
# forced include or data file (PROTOCOL.md, FR-014).
set(MG_THEORY_ORACLE_DIR "${CMAKE_CURRENT_LIST_DIR}")
mg_add_oracle_target(mg_oracle_theory SOURCES
    "${MG_THEORY_ORACLE_DIR}/main.cpp"
    "${MG_THEORY_ORACLE_DIR}/pyout.cpp"
    "${MG_THEORY_ORACLE_DIR}/passage.cpp"
    "${MG_THEORY_ORACLE_DIR}/rules.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")

add_test(NAME oracle.theory_contract COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_theory>" "-DDIR=${MG_THEORY_ORACLE_DIR}/contract"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/oracle_theory_contract"
    -P "${MG_THEORY_ORACLE_DIR}/TheoryContract.cmake")
set_tests_properties(oracle.theory_contract PROPERTIES TIMEOUT 300)
