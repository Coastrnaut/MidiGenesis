# Round 8 group G19 (round8/mg-1086-1087-lifecycle). One batch file per group, globbed by tests/repo_check/CMakeLists.txt.
# MG-1087 (the refactor plan F03-c, refactor group F03-AC01): retirement record tests/governance/retirement.json checked against the live CTest
# registry and the disposition table (governance.r8_retirement), the policy's planted cases including the AC01 removed
# RC1 file (governance.r8_retirement_selftest), and the TL-009 helper on planted tables (governance.r8_retirement_tl009).
mg_add_repo_check(NAME governance.r8_retirement_selftest CHECK retirement ARGS --self-test
    PASS_REGULAR_EXPRESSION "retirement self-test: OK")
add_test(NAME governance.r8_retirement COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
    "-DREPO=${PROJECT_SOURCE_DIR}" "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
    "-DWORK=${CMAKE_BINARY_DIR}/governance/r8_retirement"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/retirement_list.cmake")
set_tests_properties(governance.r8_retirement PROPERTIES LABELS governance TIMEOUT 600
    PASS_REGULAR_EXPRESSION "retirement: OK [(]")
add_test(NAME governance.r8_retirement_tl009 COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_BINARY_DIR}/governance/r8_retirement_tl009"
    -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/retirement_tl009.cmake")
set_tests_properties(governance.r8_retirement_tl009 PROPERTIES LABELS governance TIMEOUT 300
    PASS_REGULAR_EXPRESSION "retirement_tl009.cmake: all [0-9]+ cases ok")
