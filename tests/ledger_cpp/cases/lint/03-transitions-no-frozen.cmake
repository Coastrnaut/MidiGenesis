# US3-2 (test_ledger_lint.py): the three transition rules, frozen part off.
include("${CMAKE_CURRENT_LIST_DIR}/_transitions.cmake")
set(CASE_ARGS lint --before "${CASE_DIR}/before.json" --no-frozen)
set(EXPECT "REOPEN-NO-REASON MG-836")
