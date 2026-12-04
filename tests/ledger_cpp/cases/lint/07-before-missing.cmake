# US3-4: --before names no file: exit 2 (message on stderr).
set(CASE_ARGS lint --before "${CASE_DIR}/no-such-before.json")
set(EXPECT_EXIT 2)
set(EXPECT_EMPTY_STDOUT ON)
