# MG-3444: read-only checks of research's own records, `mg_repo_check research-records`, one test per part. The self-test
# runs the planted cases of every part.
mg_add_repo_check(NAME governance.research_records_selftest CHECK research-records ARGS --self-test
    PASS_REGULAR_EXPRESSION "research-records self-test: OK")
mg_add_repo_check(NAME governance.research_ledger_schema CHECK research-records ARGS --part ledger
    PASS_REGULAR_EXPRESSION "research ledger: OK, [0-9]+ items")
# MG-3445: source notes and file names of the research rules files.
mg_add_repo_check(NAME governance.research_rules_sources CHECK research-records ARGS --part rules
    PASS_REGULAR_EXPRESSION "research rules: OK, [0-9]+ rules files")
# MG-3446: conventions of the literature and screening registers; known old breaks are counted in
# tests/repo_check/research_registers_known.tsv.
mg_add_repo_check(NAME governance.research_registers CHECK research-records ARGS --part registers
    PASS_REGULAR_EXPRESSION "research registers: OK, [0-9]+ claim records")
# MG-3447: form of the wording proposals in the research review files.
mg_add_repo_check(NAME governance.research_proposals CHECK research-records ARGS --part proposals
    PASS_REGULAR_EXPRESSION "research proposals: OK, [0-9]+ of [0-9]+ review files")
