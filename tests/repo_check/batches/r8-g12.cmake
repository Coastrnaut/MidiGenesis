# the refactor plan group G12 readiness tooling (MG-1053 F44, documentation count and link checks). One batch file per group,
# globbed by tests/repo_check/CMakeLists.txt. The live count is at the end.
# refactor group F44-AC01..AC06 on planted TempTree roots (count 39/40, moved prose, config exception, offline links, spec
# absence, product reads).
mg_add_repo_check(NAME governance.r8_docs_count_selftest CHECK docs-count ARGS --self-test
    PASS_REGULAR_EXPRESSION "docs-count self-test: OK")
# refactor group F44-AC05 citation reachability in a disposable git repository under the build tree (skipped without git).
add_test(NAME governance.r8_docs_spec_absence_fixture
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DGIT=${GIT_EXECUTABLE}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_docs_spec_absence"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/docs_spec_absence.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(governance.r8_docs_spec_absence_fixture PROPERTIES TIMEOUT 300 LABELS "governance"
    SKIP_REGULAR_EXPRESSION "SKIPPED:")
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
add_test(NAME governance.r8_docs_count_live
    COMMAND ${CMAKE_COMMAND} "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>" -DMG_RC_CHECK=docs-count
            "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}" "-DMG_RC_GIT=${GIT_EXECUTABLE}" -DMG_RC_TRACKED=ON
            "-DMG_RC_LIST=${CMAKE_BINARY_DIR}/repo_check/governance.r8_docs_count_live.files"
            -DMG_RC_ARGC=7 ${mg_docs_count_defs} -P "${PROJECT_SOURCE_DIR}/cmake/RepoCheckDriver.cmake")
set_tests_properties(governance.r8_docs_count_live PROPERTIES TIMEOUT 300)
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "governance.r8_docs_count_live\tdocs-count")
