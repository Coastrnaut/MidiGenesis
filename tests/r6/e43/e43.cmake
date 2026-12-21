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
# The refusal of the sealed entry E43 (MG-2084 amendment 001; research ruling, 2026-12-21): the repository's runner, on a
# planted root with a synthetic stand-in holdout unsealed in the MG-776 layout, answers exit 7, evidence.refused.sealed, and
# writes nothing (run_experiment.py and freeze.py as subprocesses; git for the planted stand-in repository). No test runs
# E43 or E63 end to end; see the header of test_e43_dry_run.cpp for what must come back before any registered run. It needs
# the studio CLI, so the Qt-free core build, which has no midigenesis_ws, does not register it. Never the real holdout.
mg_r7_converted_test(
    NAME research.r6_e43_dry_run
    PROGRAM r6_e43_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e43_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e43/test_e43.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e43_dry_run COMMAND mg_core_tests r6_e43_dry_run --repo "${PROJECT_SOURCE_DIR}"
             --python "${Python3_EXECUTABLE}" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>" --git "${GIT_EXECUTABLE}"
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e43_dry_run")
    set_tests_properties(research.r6_e43_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e43_dry_run: OK"
                         TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
