# US1-8: an unknown baseline revision: refused, nothing written.
include("${CMAKE_CURRENT_LIST_DIR}/_cut.cmake")
set(CASE_ARGS extend --round 6 --baseline-rev no-such-revision-mg838)
set(EXPECT "REFUSED baseline revision no-such-revision-mg838 not found")
set(EXPECT_UNCHANGED ON)
