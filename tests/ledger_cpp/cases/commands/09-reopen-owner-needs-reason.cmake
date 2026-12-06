# test_ledger.py test_set_reopen_owner_requires_a_reason: a blank --reopen-owner reason is refused, MG-001 stays pass.
set(CASE_ARGS set MG-001 pending --reopen-owner "  ")
set(EXPECT "REFUSED MG-001: is pass; a passed feature is never reopened")
set(EXPECT_UNCHANGED ON)
