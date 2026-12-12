# MG-3444: read-only checks of research's own records, `mg_repo_check research-records`, one test per part. The self-test
# runs the planted cases of every part.
mg_add_repo_check(NAME governance.research_records_selftest CHECK research-records ARGS --self-test
    PASS_REGULAR_EXPRESSION "research-records self-test: OK")
mg_add_repo_check(NAME governance.research_ledger_schema CHECK research-records ARGS --part ledger
    PASS_REGULAR_EXPRESSION "research ledger: OK, [0-9]+ items")
