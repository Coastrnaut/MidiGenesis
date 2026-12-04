# US1-6: extend --round 5 --check-manifest on the real ledger (the committed provenance manifest equals the plan).
set(CASE_ARGS extend --round 5 --check-manifest)
set(EXPECT "manifest up to date")
set(EXPECT_EXIT 0)
set(EXPECT_UNCHANGED ON)
