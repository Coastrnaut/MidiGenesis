# MG-976 (Round 7 HD): research.r6_e29 converted to a fixture-fed C++ test (tests/r6/e29/test_e29.cpp; MG-787, R6-097).
# The old simulated-host cases (L better, tie, O better, seed-insensitive set, no `auto run`, a seam id read by the loop,
# identical L and R traces, a crash, the recorded-plan stratum) are planted run folders fed to `mg_evidence entry
# analyze --entry E29` as a subprocess; no studio process. research.r6_e29_dry_run keeps its name and runs the real
# entry bounded to one brief and one seed with the slot binaries (Qt build only). The old tests/r6/e29/test_e29.py stays
# unregistered: research.r7_equiv_e29 loads its simulated host. Included from tests/r6/experiments.cmake. Offline only,
# never of record.
mg_r7_converted_test(
    NAME research.r6_e29
    PROGRAM r6_e29 RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e29.cpp"
    SUBJECT_HEADERS tools/evidence/entries/entry.h
    SUBJECT_LIBS mg_evidence_lib
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e29/test_e29.py)
add_test(NAME research.r6_e29 COMMAND mg_core_tests r6_e29 --mg-evidence "$<TARGET_FILE:mg_evidence>"
         --repo "${PROJECT_SOURCE_DIR}" --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e29")
set_tests_properties(research.r6_e29 PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e29: OK" TIMEOUT 600)
# The bounded dry run of the real E29 entry (one brief, one seed) through the repository's runner with the slot binaries
# (T4: run_experiment.py and freeze.py as subprocesses). It needs the studio CLI, so the Qt-free core build, which has no
# midigenesis_ws, does not register it (the old test printed a skip line there).
mg_r7_converted_test(
    NAME research.r6_e29_dry_run
    PROGRAM r6_e29_dry_run RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/test_e29_dry_run.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/r6/e29/test_e29.py
    SUBPROCESS_SCRIPTS scripts/experiments/run_experiment.py scripts/experiments/freeze.py)
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e29_dry_run COMMAND mg_core_tests r6_e29_dry_run --repo "${PROJECT_SOURCE_DIR}"
             --python "${Python3_EXECUTABLE}" --dev-bin "$<TARGET_FILE_DIR:midigenesis_studio_core>"
             --work "${CMAKE_CURRENT_BINARY_DIR}/r6_e29_dry_run")
    set_tests_properties(research.r6_e29_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e29_dry_run: OK"
                         TIMEOUT 900)
endif()
