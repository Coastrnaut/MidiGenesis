# test_ledger_extend_round5.py test_pre_extend_valid_with_round5_planned.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round5()
set(CASE_ARGS validate)
set(EXPECT "ledger valid")
set(EXPECT_EXIT 0)
