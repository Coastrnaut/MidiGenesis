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
# MG-1034 (R8F24-AC02/AC03): every declared test family has exactly its declared cases registered, each with its own
# TEMP folder under <build>/test-temp; the self-test includes a crashing child beside a healthy one.
add_test(NAME governance.r8_test_families
    COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_families.cmake")
add_test(NAME governance.r8_test_families_selftest
    COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON "-DWORK=${CMAKE_BINARY_DIR}/r8_test_families"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_families.cmake")
set_tests_properties(governance.r8_test_families governance.r8_test_families_selftest
    PROPERTIES TIMEOUT 300 LABELS "governance")
# MG-1035 (refactor group F25-AC01): the exact source of every recorded entry archive is reachable in history (archive at the repack
# commit, unpacked folder and same manifest at its parent); a clone without that history reports a skip, never a pass.
add_test(NAME governance.r8_recorded_history
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/r8_recorded_history"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/recorded_history.cmake")
add_test(NAME governance.r8_recorded_history_selftest
    COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON "-DROOT=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_recorded_history_selftest"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/recorded_history.cmake")
set_tests_properties(governance.r8_recorded_history governance.r8_recorded_history_selftest
    PROPERTIES TIMEOUT 300 LABELS "governance" SKIP_REGULAR_EXPRESSION "recorded history: SKIP history not available")
