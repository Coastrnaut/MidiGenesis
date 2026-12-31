# MG-2738: a port of an old check that records no negative case, or a negative case without its failure reason, is refused
# (the planted records of batch-parity). The helper shards run the same cases, but only outside the gate.
mg_add_repo_check(NAME backlog.mg_2738.ac01_negative_needs_a_reason CHECK batch-parity ARGS --self-test
    PASS_REGULAR_EXPRESSION "batch-parity self-test: OK \\([0-9]+ cases\\)")
# MG-2738 SC-001: the committed records of MG-866 themselves: each of its 7 checks shows its retired negatives with their
# reasons, or is the one named exception.
mg_add_repo_check(NAME backlog.mg_2738.sc001_real_records_covered CHECK batch-parity ARGS --negatives
    PASS_REGULAR_EXPRESSION "batch-parity negatives: OK MG-866 7 of 7 checks \\(6 by recorded negatives, 1 by named exception\\)")
