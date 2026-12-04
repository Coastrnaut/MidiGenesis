# US3-2: --from 137 widens NO-START to earlier records.
include("${CMAKE_CURRENT_LIST_DIR}/_transitions.cmake")
set(CASE_ARGS lint --before "${CASE_DIR}/before.json" --from 137 --no-frozen)
set(EXPECT "ATTEMPT-NO-GATE MG-327")
