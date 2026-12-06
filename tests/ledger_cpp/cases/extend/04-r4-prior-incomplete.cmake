# test_ledger_extend.py test_prior_ledger_incomplete: 580 records before the extend.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round4()
string(JSON doc REMOVE "${doc}" features 579)
set(CASE_ARGS extend --round 4)
set(EXPECT "REFUSED")
set(EXPECT_UNCHANGED ON)
