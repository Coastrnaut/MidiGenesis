# Round 8 group G12 readiness tooling (MG-1053 F44, documentation count and link checks). One batch file per group,
# globbed by tests/repo_check/CMakeLists.txt. Planted roots only: the live-tree count is wired by F43 (MG-1087).
# R8F44-AC01..AC06 on planted TempTree roots (count 39/40, moved prose, config exception, offline links, spec
# absence, product reads).
mg_add_repo_check(NAME governance.r8_docs_count_selftest CHECK docs-count ARGS --self-test
    PASS_REGULAR_EXPRESSION "docs-count self-test: OK")
# R8F44-AC05 citation reachability in a disposable git repository under the build tree (skipped without git).
add_test(NAME governance.r8_docs_spec_absence_fixture
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DGIT=${GIT_EXECUTABLE}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_docs_spec_absence"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/docs_spec_absence.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(governance.r8_docs_spec_absence_fixture PROPERTIES TIMEOUT 300 LABELS "governance"
    SKIP_REGULAR_EXPRESSION "SKIPPED:")
