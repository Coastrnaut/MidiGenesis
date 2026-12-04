# US1-6: a dry run of an already applied round is refused the same way.
set(CASE_ARGS extend --round 4 --dry-run)
set(EXPECT "extend refused (1 problem(s)); nothing written")
set(EXPECT_UNCHANGED ON)
