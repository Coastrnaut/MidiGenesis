# test_ledger_extend.py test_round4_declared_but_not_appended: the round4 block without its 29 records.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
string(JSON _blk GET "${doc}" round4)
mg870_pre_round4()
string(JSON doc SET "${doc}" round4 "${_blk}")
set(CASE_ARGS validate)
set(EXPECT "ERROR ")
