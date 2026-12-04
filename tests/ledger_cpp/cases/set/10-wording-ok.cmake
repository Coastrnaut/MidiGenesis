# US2-6 (test_ledger_wording.py): a passed feature whose FR/SC id set is unchanged gets a wording note.
set(CASE_ARGS wording MG-836 --note "wording only: planted")
set(EXPECT "MG-836: wording note recorded for spec.md/plan.md at gated revision")
set(EXPECT_EXIT 0)
