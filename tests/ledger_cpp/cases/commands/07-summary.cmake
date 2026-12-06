# MG-870 (ledger.py cmd_summary): current feature, state counts and real-validation counts. The "planned, not
# appended" line depends on the plan, which grows with every amendment: it is checked by 08 and left out here.
set(CASE_ARGS summary)
set(EXPECT "states: {")
set(EXPECT_EXIT 0)
set(CASE_STDOUT_DROP "planned, not appended")
