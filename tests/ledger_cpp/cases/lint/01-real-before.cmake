# US3-1: the real ledger against a copy of itself.
file(WRITE "${CASE_DIR}/before.json" "${doc}")
set(CASE_ARGS lint --before "${CASE_DIR}/before.json")
set(EXPECT "ledger lint: OK (0 finding(s))")
set(EXPECT_EXIT 0)
