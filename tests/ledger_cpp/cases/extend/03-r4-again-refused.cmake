# test_ledger_extend.py test_extend_twice_is_refused_and_writes_nothing / test_round4_block_present: the real
# ledger declares round4 already.
set(CASE_ARGS extend --round 4)
set(EXPECT "REFUSED round4 already declared")
set(EXPECT_UNCHANGED ON)
