# test_round6_amend_sequence.py test_refused_when_rp178_missing: the ledger before any amendment (827 records)
# asked for cpptools.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_cut(827)
mg870_drop(round6_amendments)
set(CASE_ARGS amend-round6 --amendment cpptools)
set(EXPECT "apply it first")
set(EXPECT_UNCHANGED ON)
