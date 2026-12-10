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
# Pass is the exit code (every failed case ends in FATAL_ERROR), so no pass pattern can hide a failure (MG-835 rule).
set_tests_properties(governance.r8_test_select_fixture PROPERTIES TIMEOUT 600 LABELS "governance"
    SKIP_REGULAR_EXPRESSION "SKIPPED:")
# MG-1051 (R8F42-AC01, R8F45-AC03/AC05): typed release checklist and exact-candidate binding
# (specs/1051-mg-1051-typed-release-checklist-exact-candidate/contracts/release-checklist.md).
mg_add_repo_check(NAME governance.r8_release_checklist_selftest CHECK release-checklist ARGS --self-test
    PASS_REGULAR_EXPRESSION "release-checklist self-test: OK")
mg_add_repo_check(NAME governance.r8_release_checklist_data CHECK release-checklist ARGS --validate
    PASS_REGULAR_EXPRESSION "release-checklist: valid areas=15")
# Planted git repository driven end to end through cmake/release_candidate.cmake; skipped, never passed, without git.
add_test(NAME governance.r8_release_candidate
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_release_candidate" "-DGIT=${GIT_EXECUTABLE}"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/release_candidate.cmake")
set_tests_properties(governance.r8_release_candidate PROPERTIES TIMEOUT 600 LABELS "governance"
    SKIP_REGULAR_EXPRESSION "SKIPPED:")
