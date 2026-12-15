# Exercise the driver with actual skip, failure and success exits in a private CTest project.
add_test(NAME governance.repo_check_skip
    COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/repo_check_skip"
            -P "${PROJECT_SOURCE_DIR}/tests/repo_check/skip/repo_check_skip.cmake")
# Exit code only (the test-honesty check): the script ends with FATAL_ERROR when any case failed.
set_tests_properties(governance.repo_check_skip PROPERTIES TIMEOUT 600 LABELS "governance"
    FAIL_REGULAR_EXPRESSION "FAIL: ")
