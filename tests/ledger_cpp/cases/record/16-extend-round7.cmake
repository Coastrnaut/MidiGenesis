# US1-6: an unsupported round exits 2 (message on stderr).
set(CASE_ARGS extend --round 7)
set(EXPECT_EXIT 2)
set(EXPECT_EMPTY_STDOUT ON)
set(EXPECT_UNCHANGED ON)
