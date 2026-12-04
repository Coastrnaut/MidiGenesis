# US2-4 (test_ledger.py test_set_reopen_owner_override_records_reason): the owner override records the reason.
set(CASE_ARGS set MG-836 pending --reopen-owner "owner asked for a planted reopen")
set(EXPECT "MG-836: pass -> pending")
set(EXPECT_EXIT 0)
