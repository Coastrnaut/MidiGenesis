# MG-1115 (the refactor plan F43-D1): `mg_evidence reproduce --track` reads the reproduction rules from a pinned git object; no code
# opens the working-tree file. The self-test plants an opened path and one joined from pieces.
mg_add_repo_check(NAME governance.r8_reproduce_rules_readers CHECK reproduce-rules-readers
    PASS_REGULAR_EXPRESSION "reproduce-rules-readers: 2 pins, [0-9]+ cite-only, 0 defects")
mg_add_repo_check(NAME governance.r8_reproduce_rules_readers_selftest CHECK reproduce-rules-readers ARGS --self-test
    PASS_REGULAR_EXPRESSION "reproduce-rules-readers self-test: OK")
