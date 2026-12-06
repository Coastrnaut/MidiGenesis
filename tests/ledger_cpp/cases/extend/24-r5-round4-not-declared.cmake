# test_ledger_extend_round5.py test_round4_not_declared: the round4 block is missing.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round5()
mg870_drop(round4)
set(CASE_ARGS extend --round 5)
set(EXPECT "REFUSED")
set(EXPECT_UNCHANGED ON)
