# test_ledger_extend_round5.py test_extend_twice_is_refused_and_writes_nothing / test_round5_block_present.
set(CASE_ARGS extend --round 5)
set(EXPECT "REFUSED round5 already declared")
set(EXPECT_UNCHANGED ON)
