# Round 8 group G7 layout checks (round8/mg-1028-1030-split). One batch file per group, globbed by
# tests/repo_check/CMakeLists.txt, so the group edits no shared registration list. These are plain CMake -P drivers
# judged by their exit code (each stops with FATAL_ERROR on a defect), so no test-honesty reason is needed and they
# have no parity record (they are not mg_repo_check subcommands).
# MG-1028 (R8F09-AC02): no round label in checker file names, namespaces or registrations; subcommand names kept.
add_test(NAME governance.r8_repo_check_round_names
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}/tools/repo_check"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/round_names.cmake")
add_test(NAME governance.r8_repo_check_round_names_selftest
    COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_round_names"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/round_names.cmake")
add_test(NAME governance.r8_repo_check_subcommands
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DEXPECTED=${PROJECT_SOURCE_DIR}/tests/governance/r8/repo_check_subcommands.txt"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/repo_check_list.cmake")
add_test(NAME governance.r8_repo_check_subcommands_selftest
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DEXPECTED=${PROJECT_SOURCE_DIR}/tests/governance/r8/repo_check_subcommands.txt"
            -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_repo_check_list"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/repo_check_list.cmake")
set_tests_properties(governance.r8_repo_check_round_names governance.r8_repo_check_round_names_selftest
    governance.r8_repo_check_subcommands governance.r8_repo_check_subcommands_selftest
    PROPERTIES TIMEOUT 300 LABELS "governance")
