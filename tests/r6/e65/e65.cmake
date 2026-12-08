# MG-982 (Round 7 HD): research.r6_e65 converted to a fixture-fed C++ test (tests/r6/e65/test_e65.cpp). MG-819, R6-229: support, silent and announced fallbacks, a preset below the default, no genre block, a crash, no song create.
# Planted run folders are built at test time and fed to `mg_evidence entry analyze --entry E65` as a subprocess; no
# studio process, never the real holdout. Included from tests/r6/experiments.cmake. Offline only, never of record.
mg_r7_converted_test(
    NAME research.r6_e65
    PROGRAM r6_e65 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e65.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e65/test_e65.py)
add_test(NAME research.r6_e65 COMMAND mg_core_tests r6_e65 --mg-evidence "$<TARGET_FILE:mg_evidence>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e65")
set_tests_properties(research.r6_e65 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e65: OK" TIMEOUT 300
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
# The dry runs of the real E65 entry through the repository's runner with the slot binaries (T4: run_experiment.py
# and freeze.py as subprocesses, --dev-bin): the bounded run (briefs main-01 and main-02, the first non-default preset,
# from planted test overrides) where the studio catalog lists `song create`, else the registered entry, not_estimable
# after the catalog. It needs the studio CLI, so the Qt-free core build, which has no midigenesis_ws, does not register
# it (the old test printed a skip line there). Never of record.
mg_r7_converted_test(
    NAME research.r6_e65_dry_run
    PROGRAM r6_e65_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e65_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e65/test_e65.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e65_dry_run COMMAND mg_core_tests r6_e65_dry_run --repo "${PROJECT_SOURCE_DIR}"
             --python "${Python3_EXECUTABLE}" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e65_dry_run")
    set_tests_properties(research.r6_e65_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e65_dry_run: OK"
                         TIMEOUT 300 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
