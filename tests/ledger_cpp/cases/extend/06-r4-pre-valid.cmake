# test_ledger_extend.py test_pre_extend_valid_with_round4_planned: 581 records, Round 4 planned, valid.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round4()
set(CASE_ARGS validate)
set(EXPECT "ledger valid")
set(EXPECT_EXIT 0)
