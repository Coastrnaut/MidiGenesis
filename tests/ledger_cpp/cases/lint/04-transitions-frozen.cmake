# US3-2: the same with the frozen-spec part.
include("${CMAKE_CURRENT_LIST_DIR}/_transitions.cmake")
set(CASE_ARGS lint --before "${CASE_DIR}/before.json")
set(EXPECT "NO-START MG-869")
