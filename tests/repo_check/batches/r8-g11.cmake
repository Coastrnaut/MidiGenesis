# Round 8 group G11 selection and release readiness (round8/mg-1036-1052-select-release). One batch file per group,
# globbed by tests/repo_check/CMakeLists.txt, so the group edits no shared registration list.
# MG-1036 (R8F26-AC01..AC04, R8F03-AC03/AC04): dependency-aware test selection with a full-gate fallback
# (specs/1036-mg-1036-dependency-aware-test-selection/contracts/test-select.md).
mg_add_repo_check(NAME governance.r8_test_select_selftest CHECK test-select ARGS --self-test
    PASS_REGULAR_EXPRESSION "test-select self-test: OK")
# Planted git repository and planted test project (no compiler); skipped, never passed, without git.
add_test(NAME governance.r8_test_select_fixture
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_test_select" "-DGIT=${GIT_EXECUTABLE}" "-DCTEST=${CMAKE_CTEST_COMMAND}"
            "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/test_select.cmake")
set_tests_properties(governance.r8_test_select_fixture PROPERTIES TIMEOUT 600 LABELS "governance"
    PASS_REGULAR_EXPRESSION "test_select_fixture: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:")
