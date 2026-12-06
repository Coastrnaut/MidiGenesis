# test_round6_amend_sequence.py test_appends_after_rp178_and_keeps_earlier_records: on the ledger before the
# cpptools amendment (835 records, rp178 declared) `amend-round6 --amendment cpptools` appends MG-836..MG-869.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_cpptools()
set(CASE_ARGS amend-round6 --amendment cpptools)
set(EXPECT "amended round 6: 34 records appended pending (MG-836..MG-869, amendment cpptools)")
set(EXPECT_EXIT 0)
