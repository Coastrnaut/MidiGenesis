# MG-976 (Round 7 HD): research.r6_e02 converted to a fixture-fed C++ test (tests/r6/e02/test_e02.cpp; MG-783, R6-053).
# The old simulated-studio cases (flat loses the form, identical arms, reversed, fallback, THEME effect, key change under
# flat, refused REGISTER ablation, absent MG-286 sources, crashed flat realisation, the MG-286 corpus with a plan sha256
# mismatch) are planted run folders fed to `mg_evidence entry analyze --entry E02` as a subprocess; no studio process.
# The bounded dry run of the real entry with the slot binaries is research.r6_e02_dry_run (Qt build only). Included
# from tests/r6/experiments.cmake. Offline only, never of record.
mg_r7_converted_test(
    NAME research.r6_e02
    PROGRAM r6_e02 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e02.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e02/test_e02.py)
add_test(NAME research.r6_e02 COMMAND mg_core_tests r6_e02 --mg-evidence "$<TARGET_FILE:mg_evidence>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e02")
set_tests_properties(research.r6_e02 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e02: OK" TIMEOUT 900)
# The bounded dry run of the real E02 entry (two songs, one seed) through the repository's runner with the slot
# binaries (T4: run_experiment.py and freeze.py as subprocesses). It needs the studio CLI, so the Qt-free core build,
# which has no midigenesis_ws, does not register it (the old test printed a skip line there).
mg_r7_converted_test(
    NAME research.r6_e02_dry_run
    PROGRAM r6_e02_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e02_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e02/test_e02.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e02_dry_run COMMAND mg_core_tests r6_e02_dry_run --repo "${PROJECT_SOURCE_DIR}"
             --python "${Python3_EXECUTABLE}" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e02_dry_run")
    set_tests_properties(research.r6_e02_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e02_dry_run: OK"
                         TIMEOUT 900 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
