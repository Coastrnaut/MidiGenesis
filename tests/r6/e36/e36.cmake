# MG-982 (Round 7 HD): research.r6_e36 converted to a fixture-fed C++ test (tests/r6/e36/test_e36.cpp). MG-797, R6-120: planted audit, propose-only and limits reports per seed.
# Planted run folders are built at test time and fed to `mg_evidence entry analyze --entry E36` as a subprocess; no
# studio process, never the real holdout. Included from tests/r6/experiments.cmake. Offline only, never of record.
mg_r7_converted_test(
    NAME research.r6_e36
    PROGRAM r6_e36 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e36.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e36/test_e36.py)
add_test(NAME research.r6_e36 COMMAND mg_core_tests r6_e36 --mg-evidence "$<TARGET_FILE:mg_evidence>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e36")
set_tests_properties(research.r6_e36 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e36: OK" TIMEOUT 600
                     FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
# The bounded dry run of the real E36 entry through the repository's runner with the
# slot binaries (T4: run_experiment.py and freeze.py as subprocesses, --dev-bin), converted from test_e36.py's
# bounded_dry_run (MG-982 T015). It needs the studio CLI, so the Qt-free core build, which has no midigenesis_ws, does
# not register it (the old test printed a skip line there; the program prints it too when run without the studio CLI).
mg_r7_converted_test(
    NAME research.r6_e36_dry_run
    PROGRAM r6_e36_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e36_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e36/test_e36.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e36_dry_run COMMAND mg_core_tests r6_e36_dry_run --repo "${PROJECT_SOURCE_DIR}"
             --python "${Python3_EXECUTABLE}" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e36_dry_run")
    set_tests_properties(research.r6_e36_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e36_dry_run: OK"
                         TIMEOUT 600 FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
endif()
