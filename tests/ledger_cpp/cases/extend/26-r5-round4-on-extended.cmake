# test_ledger_extend_round5.py test_round4_extend_on_extended_ledger_refused: --round 4 before Round 5.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round5()
set(CASE_ARGS extend --round 4)
set(EXPECT "REFUSED")
set(EXPECT_UNCHANGED ON)
