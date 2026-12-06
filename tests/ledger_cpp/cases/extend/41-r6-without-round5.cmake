# test_ledger_extend_round6.py test_without_round5_refused: the ledger before Round 6 without the round5 block.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_cut(643)
mg870_drop(round5 round6 round6_amendments)
set(CASE_ARGS extend --round 6)
set(EXPECT "REFUSED")
set(EXPECT_UNCHANGED ON)
