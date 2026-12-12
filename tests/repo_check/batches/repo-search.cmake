# MG-3448: self-test of the plain-text search of tracked files that leaves out holdout paths and key files (planted
# temporary trees only; the repository itself is not searched, only the key-file names of its .gitignore are compared).
mg_add_repo_check(NAME governance.repo_search_selftest CHECK search ARGS --self-test
    PASS_REGULAR_EXPRESSION "search self-test: OK")
