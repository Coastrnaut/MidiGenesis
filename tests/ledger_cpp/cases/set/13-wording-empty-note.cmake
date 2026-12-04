# US2-7: an empty (blank) note exits 1 with the reason on stderr.
set(CASE_ARGS wording MG-836 --note "   ")
set(EXPECT_EMPTY_STDOUT ON)
set(EXPECT_UNCHANGED ON)
