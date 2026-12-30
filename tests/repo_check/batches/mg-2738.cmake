# MG-2738: a port of an old check that records no negative case, or a negative case without its failure reason, is refused
# (the planted records of batch-parity). The helper shards run the same cases, but only outside the gate.
mg_add_repo_check(NAME backlog.mg_2738.ac01_negative_needs_a_reason CHECK batch-parity ARGS --self-test
    PASS_REGULAR_EXPRESSION "batch-parity self-test: OK \\([0-9]+ cases\\)")
