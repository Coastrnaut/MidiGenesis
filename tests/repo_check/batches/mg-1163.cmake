# MG-1163 (every-test audit record, refactor owner decision 15): the planted cases of `mg_repo_check test-audit`
# (generation, regeneration, missing, duplicate, empty column, sign-off, tier references, slowest order). Registered in
# the gate again on 2026-12-24 (group 9, reversible lead decision under decision 446): planted tables only. The real-table
# run governance.test_audit_complete stays retired since cf1b87619f (Phase 2 D3); tests/test-audit.tsv is renewed with
# the generated lists.
mg_add_repo_check(NAME governance.test_audit_selftest CHECK test-audit ARGS --self-test
    PASS_REGULAR_EXPRESSION "test-audit self-test: OK")
