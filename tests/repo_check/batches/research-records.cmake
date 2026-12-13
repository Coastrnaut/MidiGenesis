# MG-3444: read-only checks of research's own records, `mg_repo_check research-records`, one test per part. The self-test
# runs the planted cases of every part.
mg_add_repo_check(NAME governance.research_records_selftest CHECK research-records ARGS --self-test
    PASS_REGULAR_EXPRESSION "research-records self-test: OK")
mg_add_repo_check(NAME governance.research_ledger_schema CHECK research-records ARGS --part ledger
    PASS_REGULAR_EXPRESSION "research ledger: OK, [0-9]+ items")
# MG-3445: source notes and file names of the research rules files. No file at all is a failure.
mg_add_repo_check(NAME governance.research_rules_sources CHECK research-records ARGS --part rules
    PASS_REGULAR_EXPRESSION "research rules: OK, [1-9][0-9]* rules files")
# MG-3446, MG-3447: the parts `registers` and `proposals` have no test of their own here. The literature records they
# read are kept on branch research/paper, and research runs both parts there. Their planted cases run in the self-test.
