# Round 8 group G2 census and baseline (round8/mg-1005-1010-census). One batch file per group, globbed by
# tests/repo_check/CMakeLists.txt, so the group edits no shared registration list.
# MG-1005 (R8F05-AC02, R8F05-AC05): test census from the CTest json-v1 listing (no test run) with a bounded inventory.
mg_add_repo_check(NAME governance.r8_test_census_selftest CHECK test-census ARGS --self-test
    PASS_REGULAR_EXPRESSION "test-census self-test: OK")
add_test(NAME governance.r8_test_census
    COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DGIT=${GIT_EXECUTABLE}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_test_census"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/test_census.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure), so no test-honesty reason is needed.
set_tests_properties(governance.r8_test_census PROPERTIES TIMEOUT 600 LABELS "governance")
