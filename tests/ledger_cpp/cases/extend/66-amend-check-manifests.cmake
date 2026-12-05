# test_ledger_extend_round6.py test_check_manifest (amendments): the cpptools amendment manifest is up to date. MG-870:
# named with --amendment so a later amendment (whose manifest the retired Python tool cannot read) does not change
# the case's output.
set(CASE_ARGS amend-round6 --check-manifest --amendment cpptools)
set(EXPECT "up to date")
set(EXPECT_EXIT 0)
set(EXPECT_UNCHANGED ON)
