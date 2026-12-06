# test_round6_amend_sequence.py test_second_run_refused_idempotent: cpptools is in the ledger already.
set(CASE_ARGS amend-round6 --amendment cpptools)
set(EXPECT "already applied")
set(EXPECT_UNCHANGED ON)
