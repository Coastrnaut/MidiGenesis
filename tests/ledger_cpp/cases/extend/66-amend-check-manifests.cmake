# test_ledger_extend_round6.py test_check_manifest (amendments): every amendment manifest is up to date.
set(CASE_ARGS amend-round6 --check-manifest)
set(EXPECT "up to date")
set(EXPECT_EXIT 0)
set(EXPECT_UNCHANGED ON)
