# MG-1053 (documentation count and link checks): the planted cases of docs-count and the spec-absence fixture.
# Registered again in the gate on 2026-12-24 (converge T020, T021; reversible lead decision under decision 446): they run
# on planted roots and a disposable repository only, so no edit of a real file can make them fail. The live count
# (governance.r8_docs_count_live, MG-1126) stays retired since cf1b87619f.
mg_add_repo_check(NAME governance.r8_docs_count_selftest CHECK docs-count ARGS --self-test
    PASS_REGULAR_EXPRESSION "docs-count self-test: OK")
# Citation reachability in a disposable git repository under the build tree (skipped without git).
add_test(NAME governance.r8_docs_spec_absence_fixture
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DGIT=${GIT_EXECUTABLE}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_docs_spec_absence"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/docs_spec_absence.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure) and its OK line.
set_tests_properties(governance.r8_docs_spec_absence_fixture PROPERTIES TIMEOUT 300 LABELS "governance"
    PASS_REGULAR_EXPRESSION "r8_docs_spec_absence: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:")
# MG-1126: the documents of the repository itself against the limit, with the rules and the limit of tools/repo_check/data.
# Only files that git tracks are counted. The limit may not be above the number of rows of the count record;
# cmake/docs_count_record.cmake lowers both after a cleanup.
# Judged by its exit code: the totals are printed on a failure too.
# Registered here and not with mg_add_repo_check, which also lists new files that git does not track.
set(mg_docs_count_args --live --rules "${PROJECT_SOURCE_DIR}/tools/repo_check/data/docs-count-rules.tsv"
    --max-file "${PROJECT_SOURCE_DIR}/tools/repo_check/data/docs-count-max.txt"
    --ratchet-record "${PROJECT_SOURCE_DIR}/specs/1126-mg-1126-permanent-count-check-final-recount/count-record-2.tsv")
set(mg_docs_count_defs "")
foreach(i RANGE 6)
    list(GET mg_docs_count_args ${i} arg)
    list(APPEND mg_docs_count_defs "-DMG_RC_ARG${i}=${arg}")
endforeach()
