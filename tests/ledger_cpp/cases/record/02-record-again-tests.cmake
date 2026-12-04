# US1-2: record the same manifest again for MG-836 (same run id: checks replaced, evidence not duplicated) with --tests.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
set(CASE_ARGS record MG-836 "${MG838_MANIFEST}" --tests "^governance\\.")
set(EXPECT "recorded ")
set(EXPECT_EXIT 0)
