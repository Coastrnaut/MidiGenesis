# Round 8 group G8 test layout checks (round8/mg-1033-1035-testlayout). One batch file per group, globbed by
# tests/repo_check/CMakeLists.txt, so the group edits no shared registration list. Plain CMake -P drivers judged by
# their exit code (each stops with FATAL_ERROR on a defect), so no test-honesty reason is needed.
# MG-1033 (refactor group F24-AC04): no active file names a moved-away test folder; every new folder exists; no old folder is left.
add_test(NAME governance.r8_test_paths
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_paths.cmake")
add_test(NAME governance.r8_test_paths_selftest
    COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_test_paths"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_paths.cmake")
set_tests_properties(governance.r8_test_paths governance.r8_test_paths_selftest
    PROPERTIES TIMEOUT 300 LABELS "governance")
