# US3-4: --before is JSON without a features list: exit 2.
file(WRITE "${CASE_DIR}/before.json" "{\"features\": 1}")
set(CASE_ARGS lint --before "${CASE_DIR}/before.json")
set(EXPECT_EXIT 2)
set(EXPECT_EMPTY_STDOUT ON)
