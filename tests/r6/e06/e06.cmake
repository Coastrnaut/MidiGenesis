# MG-976 (Round 7 HD): research.r6_e06 converted to a fixture-fed C++ test (tests/r6/e06/test_e06.cpp; MG-775, R6-031).
# The old simulated studio and MCP host cases (all commit, a fifth of the adjacent proposals refused, a lost concurrent
# change, a refused disjoint proposal, missing commands, a crashed lock step, a tampered cases.json, the refusal codes)
# are planted run folders, each pair laid out from the plan that `mg_evidence entry step --entry E06 --step plan`
# answers, fed to `mg_evidence entry analyze --entry E06` as a subprocess; no studio process. The bounded dry run of the
# real entry with the slot binaries is research.r6_e06_dry_run (Qt build only). Included from
# tests/r6/experiments.cmake. Offline only, never of record.
mg_r7_converted_test(
    NAME research.r6_e06
    PROGRAM r6_e06 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e06.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e06/test_e06.py)
add_test(NAME research.r6_e06 COMMAND mg_core_tests r6_e06 --mg-evidence "$<TARGET_FILE:mg_evidence>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e06")
set_tests_properties(research.r6_e06 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e06: OK" TIMEOUT 900)
# The bounded dry run of the real E06 entry (four frozen pairs on main-01 and main-02 by the CASE_IDS test override)
# through the repository's runner with the slot binaries (T4: run_experiment.py and freeze.py as subprocesses). It
# needs the studio CLI and the MCP host, so the Qt-free core build, which has neither, does not register it (the old
# test printed a skip line there).
mg_r7_converted_test(
    NAME research.r6_e06_dry_run
    PROGRAM r6_e06_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e06_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e06/test_e06.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp)
    add_test(NAME research.r6_e06_dry_run COMMAND mg_core_tests r6_e06_dry_run --repo "${PROJECT_SOURCE_DIR}"
             --python "${Python3_EXECUTABLE}" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e06_dry_run")
    set_tests_properties(research.r6_e06_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e06_dry_run: OK"
                         TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
