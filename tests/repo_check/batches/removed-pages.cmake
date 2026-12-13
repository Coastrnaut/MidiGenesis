# MG-1123: the pages that the documentation cleanup removed are still in the git history (local git objects only).
mg_add_repo_check(NAME governance.removed_pages_selftest CHECK removed-pages ARGS --self-test
    PASS_REGULAR_EXPRESSION "removed-pages self-test: OK")
add_test(NAME governance.removed_pages_in_history
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DGIT=${GIT_EXECUTABLE}"
            "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/repo_check/removed_pages"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/removed_pages.cmake")
# Judged by its exit code.
set_tests_properties(governance.removed_pages_in_history PROPERTIES TIMEOUT 300 LABELS "governance"
    SKIP_REGULAR_EXPRESSION "SKIPPED:")
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "governance.removed_pages_in_history\tremoved-pages")
