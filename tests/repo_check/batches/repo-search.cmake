# MG-3448: self-test of the plain-text repository search that always leaves out holdout locations (planted temporary
# trees only; the repository itself is not searched).
mg_add_repo_check(NAME governance.repo_search_selftest CHECK search ARGS --self-test
    PASS_REGULAR_EXPRESSION "search self-test: OK")
