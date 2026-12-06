# test_ledger_extend_round5.py test_prior_ledger_without_amendment: MG-611 (Round 4 owner amendment) missing.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round5()
string(JSON doc REMOVE "${doc}" features 610)
set(CASE_ARGS extend --round 5)
set(EXPECT "REFUSED")
set(EXPECT_UNCHANGED ON)
