# test_ledger_extend_round5.py test_extend_appends_32_pending_and_keeps_prior_records: on the ledger before Round 5
# (611 records, Round 4 owner amendment MG-611 included) `extend --round 5` appends MG-612..MG-643 and the round5 block.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round5()
set(CASE_ARGS extend --round 5)
set(EXPECT "extended round 5: 32 records appended")
set(EXPECT_EXIT 0)
