# US2-1: pending -> in_progress (no started.json for MG-869: started_utc becomes the clock time).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
mg838_plant_pending(868)
set(CASE_ARGS set MG-869 in_progress)
set(EXPECT "MG-869: pending -> in_progress")
set(EXPECT_EXIT 0)
