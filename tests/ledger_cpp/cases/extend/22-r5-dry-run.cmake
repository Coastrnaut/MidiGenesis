# test_ledger_extend_round5.py test_dry_run_writes_nothing.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg870.cmake")
mg870_pre_round5()
set(CASE_ARGS extend --round 5 --dry-run)
set(EXPECT "dry run")
set(EXPECT_EXIT 0)
set(EXPECT_UNCHANGED ON)
