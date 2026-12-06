# test_round6_amend_sequence.py test_dry_run_writes_nothing.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_cpptools()
set(CASE_ARGS amend-round6 --amendment cpptools --dry-run)
set(EXPECT "dry run: would append 34 records")
set(EXPECT_EXIT 0)
set(EXPECT_UNCHANGED ON)
