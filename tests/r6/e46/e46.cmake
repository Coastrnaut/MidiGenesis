# MG-982 (Round 7 HD): research.r6_e46 converted to a fixture-fed C++ test (tests/r6/e46/test_e46.cpp). MG-802, R6-157: planted mg.bench.v1 censuses (slopes, superlinear, zero, missing, failed, absent cells, no bench run, timeout).
# Planted run folders are built at test time and fed to `mg_evidence entry analyze --entry E46` as a subprocess; no
# studio process, never the real holdout. Included from tests/r6/experiments.cmake. Offline only, never of record.
mg_r7_converted_test(
    NAME research.r6_e46
    PROGRAM r6_e46 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e46.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e46/test_e46.py)
add_test(NAME research.r6_e46 COMMAND mg_core_tests r6_e46 --mg-evidence "$<TARGET_FILE:mg_evidence>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e46")
set_tests_properties(research.r6_e46 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e46: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
# The bounded dry run of the real E46 entry (the smoke grid, BARS 8 and 16, TRACKS 1 and 2, 2 iterations, from planted
# test overrides) through the repository's runner with the slot binaries (T4: run_experiment.py and freeze.py as
# subprocesses, --dev-bin). It needs the studio CLI, so the Qt-free core build, which has no midigenesis_ws, does not
# register it (the old test printed a skip line there). Never of record.
mg_r7_converted_test(
    NAME research.r6_e46_dry_run
    PROGRAM r6_e46_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e46_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e46/test_e46.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e46_dry_run COMMAND mg_core_tests r6_e46_dry_run --repo "${PROJECT_SOURCE_DIR}"
             --python "${Python3_EXECUTABLE}" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e46_dry_run")
    set_tests_properties(research.r6_e46_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e46_dry_run: OK"
                         TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
