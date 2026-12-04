# US2-4 (test_ledger.py test_set_refuses_reopening_a_passed_feature): pass -> pending without the owner override.
set(CASE_ARGS set MG-836 pending)
set(EXPECT "REFUSED MG-836: is pass; a passed feature is never reopened")
set(EXPECT_UNCHANGED ON)
