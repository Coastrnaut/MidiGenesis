# test_ledger_extend_round5.py test_round5_declared_but_not_appended.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
string(JSON _blk GET "${doc}" round5)
mg870_pre_round5()
string(JSON doc SET "${doc}" round5 "${_blk}")
set(CASE_ARGS validate)
set(EXPECT "ERROR ")
