# US1-7: extend --round 6 on the cut ledger appends the 184 records and the round6 block.
include("${CMAKE_CURRENT_LIST_DIR}/_cut.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/_pinned_plan.cmake")
set(CASE_ARGS extend --round 6 ${MG870_PINNED_MANIFEST})
set(EXPECT "extended round 6: 184 records appended")
set(EXPECT_EXIT 0)
