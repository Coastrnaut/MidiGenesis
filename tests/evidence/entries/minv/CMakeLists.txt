# the refactor plan MG-1016 (F31-B): invariant-only tests for the invariant-tests entries of the MG-1015 crosswalk, plus the
# kept invariants of E29 and E31 (specs/1016-mg-1016-invariant-only-tests-18-entries). Fixture-fed C++ programs on the
# r7_entry_cases harness (recorded dev cases, `mg_evidence entry analyze` as a subprocess; no studio, provider,
# registered run or out/), each with a --mutate run registered WILL_FAIL; and the retained-invariant map
# (invariants.tsv) with its check and planted self-test.
if(TARGET mg_evidence AND TARGET r7_entry_cases)
set(_mg_minv_args --evidence "$<TARGET_FILE:mg_evidence>" --src "${PROJECT_SOURCE_DIR}")
mg_r7_converted_test(
    NAME evidence.r8_inv_step_loops
    PROGRAM r8_inv_step_loops RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/inv_step_loops.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e17/recorded
    OLD_HARNESS none)
add_test(NAME evidence.r8_inv_step_loops COMMAND mg_core_tests r8_inv_step_loops ${_mg_minv_args}
         --work "${CMAKE_CURRENT_BINARY_DIR}/r8_inv_step_loops")
set_tests_properties(evidence.r8_inv_step_loops PROPERTIES LABELS evidence TIMEOUT 900
                     PASS_REGULAR_EXPRESSION "r8_inv_step_loops: OK" FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
add_test(NAME evidence.r8_inv_step_loops_mutant COMMAND mg_core_tests r8_inv_step_loops ${_mg_minv_args} --mutate drop-timeout
         --work "${CMAKE_CURRENT_BINARY_DIR}/r8_inv_step_loops_mutant")
set_tests_properties(evidence.r8_inv_step_loops_mutant PROPERTIES LABELS evidence TIMEOUT 900 WILL_FAIL TRUE)
mg_r7_converted_test(
    NAME evidence.r8_inv_pair_fields
    PROGRAM r8_inv_pair_fields RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/inv_pair_fields.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e42/recorded
    OLD_HARNESS none)
add_test(NAME evidence.r8_inv_pair_fields COMMAND mg_core_tests r8_inv_pair_fields ${_mg_minv_args}
         --work "${CMAKE_CURRENT_BINARY_DIR}/r8_inv_pair_fields")
set_tests_properties(evidence.r8_inv_pair_fields PROPERTIES LABELS evidence TIMEOUT 900
                     PASS_REGULAR_EXPRESSION "r8_inv_pair_fields: OK" FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
add_test(NAME evidence.r8_inv_pair_fields_mutant COMMAND mg_core_tests r8_inv_pair_fields ${_mg_minv_args} --mutate keep-set
         --work "${CMAKE_CURRENT_BINARY_DIR}/r8_inv_pair_fields_mutant")
set_tests_properties(evidence.r8_inv_pair_fields_mutant PROPERTIES LABELS evidence TIMEOUT 900 WILL_FAIL TRUE)
mg_r7_converted_test(
    NAME evidence.r8_inv_by_construction
    PROGRAM r8_inv_by_construction RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/inv_by_construction.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES tests/r6/r7/entry_cases.h
    ALLOW_LINKS r7_entry_cases
    FIXTURES tests/r6/e31/recorded
    OLD_HARNESS none)
add_test(NAME evidence.r8_inv_by_construction COMMAND mg_core_tests r8_inv_by_construction ${_mg_minv_args}
         --work "${CMAKE_CURRENT_BINARY_DIR}/r8_inv_by_construction")
set_tests_properties(evidence.r8_inv_by_construction PROPERTIES LABELS evidence TIMEOUT 900
                     PASS_REGULAR_EXPRESSION "r8_inv_by_construction: OK" FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:")
add_test(NAME evidence.r8_inv_by_construction_mutant COMMAND mg_core_tests r8_inv_by_construction ${_mg_minv_args} --mutate c-differs
         --work "${CMAKE_CURRENT_BINARY_DIR}/r8_inv_by_construction_mutant")
set_tests_properties(evidence.r8_inv_by_construction_mutant PROPERTIES LABELS evidence TIMEOUT 900 WILL_FAIL TRUE)
# The invariant map names cli.* and studio tests, which exist only in the Qt build.
if(MIDIGENESIS_BUILD_QT)
add_test(NAME evidence.r8_invariant_map
         COMMAND "${CMAKE_COMMAND}" "-DREPO=${PROJECT_SOURCE_DIR}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
                 "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DCONFIG=$<CONFIG>" -P "${CMAKE_CURRENT_LIST_DIR}/invariant_map.cmake")
set_tests_properties(evidence.r8_invariant_map PROPERTIES LABELS evidence TIMEOUT 300
                     FAIL_REGULAR_EXPRESSION "invariant_map: FAIL")
endif()
add_test(NAME evidence.r8_invariant_map_selftest
         COMMAND "${CMAKE_COMMAND}" "-DREPO=${PROJECT_SOURCE_DIR}"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_invariant_map_selftest"
                 -P "${CMAKE_CURRENT_LIST_DIR}/invariant_map_selftest.cmake")
set_tests_properties(evidence.r8_invariant_map_selftest PROPERTIES LABELS evidence TIMEOUT 300)
endif()
