# test_ledger_extend.py test_appended_without_declaration: 610 records without the round4 block.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_cut(610)
mg870_drop(round4 round5 round6 round6_amendments)
string(JSON doc SET "${doc}" current [["MG-301"]])
set(CASE_ARGS validate)
set(EXPECT "ERROR ")
