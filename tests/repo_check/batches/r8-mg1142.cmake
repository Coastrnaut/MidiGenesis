# Round 8 MG-1142 (crosswalk T24, research acceptance b81 section 3): a repository check without evidence is a CTest
# skip, never a pass. governance.r8_repo_check_skip proves the driver pass-through of exit 77 (planted CTest folder),
# that both DAW report registrations carry SKIP_RETURN_CODE 77 (a planted registration without it is rejected) and,
# where the local evidence is absent, that their registered commands exit 77. A batch file of its own (globbed by
# tests/repo_check/CMakeLists.txt), so no shared registration list is edited.
add_test(NAME governance.r8_repo_check_skip
    COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_repo_check_skip"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/repo_check_skip.cmake")
# Exit code only (governance.r6_test_honesty): the script ends with FATAL_ERROR when any case failed.
set_tests_properties(governance.r8_repo_check_skip PROPERTIES TIMEOUT 600 LABELS "governance"
    FAIL_REGULAR_EXPRESSION "FAIL: ")
