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

# MG-1050 (R8F34): port fidelity of mg_oracle_theory to the frozen Python reference on the committed development
# fixtures (parity/TheoryParity.cmake; needs Python 3 for the reference, the script stops with a message without it).
add_test(NAME oracle.theory_parity COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_theory>" "-DPYTHON=${Python3_EXECUTABLE}" "-DROOT=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/oracles/theory/parity" -P "${MG_THEORY_ORACLE_DIR}/parity/TheoryParity.cmake")
set_tests_properties(oracle.theory_parity PROPERTIES TIMEOUT 1800 PROCESSORS 2)

# MG-1050: E51/E52 call-site boundary on synthetic replay passages, plus two planted failing oracles that must fail.
add_test(NAME oracle.theory_entry_boundary COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_theory>" "-DDIR=${MG_THEORY_ORACLE_DIR}/boundary"
    -P "${MG_THEORY_ORACLE_DIR}/boundary/EntryBoundary.cmake")
set_tests_properties(oracle.theory_entry_boundary PROPERTIES TIMEOUT 300)
foreach(_mg_stub exit5 badjson)
    add_test(NAME oracle.theory_entry_boundary_planted_${_mg_stub} COMMAND ${CMAKE_COMMAND}
        "-DORACLE=$<TARGET_FILE:mg_oracle_theory>" "-DDIR=${MG_THEORY_ORACLE_DIR}/boundary"
        "-DSTUB=${MG_THEORY_ORACLE_DIR}/boundary/stub_${_mg_stub}.cmake"
        -P "${MG_THEORY_ORACLE_DIR}/boundary/EntryBoundary.cmake")
    set_tests_properties(oracle.theory_entry_boundary_planted_${_mg_stub} PROPERTIES TIMEOUT 300 WILL_FAIL TRUE)
endforeach()
