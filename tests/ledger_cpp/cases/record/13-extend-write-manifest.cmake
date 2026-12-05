# US1-6: extend --round 6 --write-manifest to each tool's own scratch file; the two manifests must be byte-identical.
include("${CMAKE_CURRENT_LIST_DIR}/_pinned_plan.cmake")
set(CASE_ARGS extend --round 6 --write-manifest --manifest "@SIDE@/ledger-append.json")
set(COMPARE_FILES ledger-append.json)
set(EXPECT "wrote ")
set(EXPECT_EXIT 0)
set(EXPECT_UNCHANGED ON)
