# test_ledger_extend.py test_extend_appends_29_pending_and_keeps_prior_records: on the ledger before Round 4
# (581 records) `extend --round 4` appends MG-582..MG-610 pending and the round4 block; prior records unchanged.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round4()
set(CASE_ARGS extend --round 4)
set(EXPECT "extended round 4: 29 records appended")
set(EXPECT_EXIT 0)
