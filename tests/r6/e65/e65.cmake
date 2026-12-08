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
# The bounded dry run of the real E65 entry is not converted yet: the old test (kept on disk as the oracle) runs it,
# with its simulated part, as research.r6_e65_dry_run where the studio CLI exists (its oracle fixtures and
# environment are copied from research.r6_e65 in tests/evidence/entries/CMakeLists.txt).
if(TARGET midigenesis_ws)
    add_test(NAME research.r6_e65_dry_run COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_LIST_DIR}/test_e65.py"
             ${_mg_r6x_bins})
    set_tests_properties(research.r6_e65_dry_run PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_e65: OK" TIMEOUT 300)
    set_property(GLOBAL APPEND PROPERTY MG_R7_LEGACY_DRY_RUNS e65)
endif()
