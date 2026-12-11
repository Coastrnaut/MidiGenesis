# Round 8 group G7 layout checks (round8/mg-1028-1030-split). One batch file per group, globbed by
# tests/repo_check/CMakeLists.txt, so the group edits no shared registration list. These are plain CMake -P drivers
# judged by their exit code (each stops with FATAL_ERROR on a defect), so no test-honesty reason is needed and they
# have no parity record (they are not mg_repo_check subcommands).
# MG-1028 (R8F09-AC02): no round label in checker file names, namespaces or registrations; subcommand names kept.
add_test(NAME governance.r8_repo_check_round_names
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}/tools/repo_check"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/round_names.cmake")
add_test(NAME governance.r8_repo_check_round_names_selftest
    COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_round_names"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/round_names.cmake")
add_test(NAME governance.r8_repo_check_subcommands
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DEXPECTED=${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/repo_check_subcommands.txt"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/repo_check_list.cmake")
add_test(NAME governance.r8_repo_check_subcommands_selftest
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DEXPECTED=${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/repo_check_subcommands.txt"
            -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_repo_check_list"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/repo_check_list.cmake")
set_tests_properties(governance.r8_repo_check_round_names governance.r8_repo_check_round_names_selftest
    governance.r8_repo_check_subcommands governance.r8_repo_check_subcommands_selftest
    PROPERTIES TIMEOUT 300 LABELS "governance")
# MG-1029 (R8F09-AC04/AC05): include edges between product subsystems are recorded (a new edge fails, a removed one
# warns), and no build, test or tool file names a moved source path that no longer exists.
add_test(NAME governance.r8_module_edges
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/module_edges.cmake")
add_test(NAME governance.r8_module_edges_selftest
    COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_module_edges"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/module_edges.cmake")
add_test(NAME governance.r8_source_paths
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/source_paths.cmake")
add_test(NAME governance.r8_source_paths_selftest
    COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_source_paths"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/source_paths.cmake")
set_tests_properties(governance.r8_module_edges governance.r8_module_edges_selftest
    governance.r8_source_paths governance.r8_source_paths_selftest
    PROPERTIES TIMEOUT 300 LABELS "governance")
