# Round 8 group G12 readiness tooling (MG-1053 F44, documentation count and link checks). One batch file per group,
# globbed by tests/repo_check/CMakeLists.txt. The live count is at the end.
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
# MG-1126: the documents of the repository itself against the limit, with the rules and the limit of tools/repo_check/data.
# --ratchet-prev is the total of the last count record (specs/1126-.../count-record-2.tsv); it changes only with a record.
# Judged by its exit code: the totals are printed on a failure too.
mg_add_repo_check(NAME governance.r8_docs_count_live CHECK docs-count
    ARGS --live --max-file "${PROJECT_SOURCE_DIR}/tools/repo_check/data/docs-count-max.txt" --ratchet-prev 563
         --rules "${PROJECT_SOURCE_DIR}/tools/repo_check/data/docs-count-rules.tsv")
