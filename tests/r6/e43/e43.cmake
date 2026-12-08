# MG-976 (Round 7 HD): research.r6_e43 converted to a fixture-fed C++ test (tests/r6/e43/test_e43.cpp; MG-800, R6-148).
# The old simulated-studio cases (respond, contrary, mixed, holdout problems, level-set mismatch, crash, fallback, the
# raw table of a run of record) are planted run folders with a planted MG-717 level-set root, fed to
# `mg_evidence entry analyze --entry E43` as a subprocess; no studio process, never the real holdout. Included from
# tests/r6/experiments.cmake. Offline only, never of record.
mg_r7_converted_test(
    NAME research.r6_e43
    PROGRAM r6_e43 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e43.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e43/test_e43.py)
add_test(NAME research.r6_e43 COMMAND mg_core_tests r6_e43 --mg-evidence "$<TARGET_FILE:mg_evidence>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e43")
set_tests_properties(research.r6_e43 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e43: OK" TIMEOUT 900
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
# The bounded dry run of the real E43 entry on a stand-in holdout unsealed in the MG-776 layout is not converted yet:
# the old test (kept on disk: research.r7_equiv_e43 imports its Sim) runs it, with its simulated part, as
# research.r6_e43_dry_run where the studio CLI exists (it loads the wave-2 oracle export and E39's declaration).
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e43_dry_run COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_LIST_DIR}/test_e43.py"
             ${_mg_r6x_bins})
    set_tests_properties(research.r6_e43_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e43: OK" TIMEOUT 900
                         FIXTURES_REQUIRED "r7_oracle_wave2;r7_oracle_e39"
                         ENVIRONMENT "MG_R7_ORACLE=${CMAKE_BINARY_DIR}/evidence/r7-oracle/wave2;MG_R7_ORACLE_E39=${CMAKE_BINARY_DIR}/evidence/r7-oracle/e39")
endif()
