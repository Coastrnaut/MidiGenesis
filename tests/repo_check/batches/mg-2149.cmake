# MG-2149: the research ledger check refuses free-text statuses and reads evidence pointers (tools/repo_check/checks/
# research_ledger.cpp). Runs the planted cases of `mg_repo_check research-records` only (small ledgers in temporary
# folders); it never reads docs/lab/paper/ledger.json, which research owns.
mg_add_repo_check(NAME backlog.cap_0517.ac01_add_checker_research_ledger CHECK research-records ARGS --self-test
    PASS_REGULAR_EXPRESSION "research-records self-test: OK")
