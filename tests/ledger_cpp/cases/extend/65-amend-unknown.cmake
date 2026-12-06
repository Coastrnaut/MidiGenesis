# test_round6_amend_sequence.py test_unknown_amendment_refused.
set(CASE_ARGS amend-round6 --amendment nope)
set(EXPECT "is not in the id map")
set(EXPECT_UNCHANGED ON)
