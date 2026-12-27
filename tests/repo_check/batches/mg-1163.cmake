# MG-1163 (every-test audit record, refactor owner decision 15). Registered in the gate again on 2026-12-24 (group 9,
# reversible lead decision under decision 446), planted inputs only:
# - governance.test_audit_selftest: the id, sign-off and cell-escape helpers (3 cases of `mg_repo_check test-audit --self-test`);
# - governance.test_audit_planted: the 16 planted cases of tests/governance/repo_structure/test_audit/ (generation,
#   regeneration, missing and duplicate pair, duplicate id, empty column, unsigned, bad disposition and sign-off,
#   missing dispositions row, unknown tier id, slowest order), through test_audit.cmake without a build listing, so the
#   real-table part does not run.
# The real-table run governance.test_audit_complete stays retired since cf1b87619f (Phase 2 D3); tests/test-audit.tsv is
# renewed with the generated lists.
mg_add_repo_check(NAME governance.test_audit_selftest CHECK test-audit ARGS --self-test
    PASS_REGULAR_EXPRESSION "test-audit self-test: OK")
add_test(NAME governance.test_audit_planted
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/test_audit_planted"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_audit.cmake")
set_tests_properties(governance.test_audit_planted PROPERTIES TIMEOUT 300 LABELS "governance"
    PASS_REGULAR_EXPRESSION "test_audit.cmake: all cases ok")
