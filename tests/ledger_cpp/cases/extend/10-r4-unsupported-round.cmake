# test_ledger_extend.py test_unsupported_round: --round 3 exits 2 (message on stderr), nothing written.
set(CASE_ARGS extend --round 3)
set(EXPECT_EXIT 2)
set(EXPECT_EMPTY_STDOUT ON)
set(EXPECT_UNCHANGED ON)
