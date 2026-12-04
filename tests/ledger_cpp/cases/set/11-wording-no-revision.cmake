# US2-7 (test_ledger_wording.py test_wording_requires_a_gated_revision).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
mg838_plant_pending(868)
set(CASE_ARGS wording MG-869 --note "x")
set(EXPECT "REFUSED MG-869: no gated revision (source_revision) to compare against")
set(EXPECT_UNCHANGED ON)
