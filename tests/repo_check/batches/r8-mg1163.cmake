# the refactor plan MG-1163 (refactor owner decision 15): every-test audit record tests/test-audit.tsv. A batch file of its own (globbed by
# tests/repo_check/CMakeLists.txt), so no shared registration list is edited.
mg_add_repo_check(NAME governance.test_audit_selftest CHECK test-audit ARGS --self-test
    PASS_REGULAR_EXPRESSION "test-audit self-test: OK")
add_test(NAME governance.test_audit_complete
    COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/test_audit_complete"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_audit.cmake")
set_tests_properties(governance.test_audit_complete PROPERTIES TIMEOUT 300 LABELS "governance"
    PASS_REGULAR_EXPRESSION "test_audit.cmake: all cases ok")
