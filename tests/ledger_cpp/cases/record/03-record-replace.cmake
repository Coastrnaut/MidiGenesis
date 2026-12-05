# US1-2: --replace drops the earlier checks and evidence before recording.
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
set(CASE_ARGS record MG-836 "${MG838_MANIFEST}" --replace)
set(EXPECT "recorded ")
set(EXPECT_EXIT 0)
