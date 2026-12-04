# US1-1: record the recorded gate manifest of MG-836 for a pending feature (MG-869, planted pending).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
mg838_plant_pending(868)
set(CASE_ARGS record MG-869 "${MG838_MANIFEST}")
set(EXPECT "recorded ")
set(EXPECT_EXIT 0)
