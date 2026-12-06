# test_ledger_extend_round6.py test_before_round6_refused: the ledger before Round 6 (643 records).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_cut(643)
mg870_drop(round6 round6_amendments)
string(JSON doc SET "${doc}" current [["MG-643"]])
set(CASE_ARGS amend-round6 --amendment rp178)
set(EXPECT "REFUSED")
set(EXPECT_UNCHANGED ON)
