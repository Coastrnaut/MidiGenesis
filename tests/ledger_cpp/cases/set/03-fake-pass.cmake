# US2-2 (test_ledger.py test_set_refuses_and_preserves_state): pass without checks is refused, nothing written.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
mg838_plant_pending(868)
set(CASE_ARGS set MG-869 pass)
set(EXPECT "REFUSED MG-869: pass without checks (fake pass)")
set(EXPECT_UNCHANGED ON)
