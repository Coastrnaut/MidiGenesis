# US1-7: the same as a dry run: nothing written.
include("${CMAKE_CURRENT_LIST_DIR}/_cut.cmake")
set(CASE_ARGS extend --round 6 --dry-run)
set(EXPECT "dry run: would append 184 records")
set(EXPECT_EXIT 0)
set(EXPECT_UNCHANGED ON)
