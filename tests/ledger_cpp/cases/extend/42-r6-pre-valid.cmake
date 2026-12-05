# test_ledger_extend_round6.py test_validate_both_states (pre-extend): 643 records, Round 6 planned, valid.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_cut(643)
mg870_drop(round6 round6_amendments)
string(JSON doc SET "${doc}" current [["MG-643"]])
set(CASE_ARGS validate)
set(EXPECT "ledger valid")
set(EXPECT_EXIT 0)
