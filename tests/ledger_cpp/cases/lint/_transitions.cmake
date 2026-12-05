# Shared setup of lint cases 03-05 (not a case): before = the real ledger; after: MG-836 pass -> pending without a new
# note (REOPEN-NO-REASON), MG-327 attempts raised without a new gate run (ATTEMPT-NO-GATE), MG-869 pending ->
# in_progress without a start time or started.json (NO-START).
include("${CMAKE_CURRENT_LIST_DIR}/../_mg838.cmake")
mg838_plant_pending(868)
# A spec folder that never exists, so the bound started.json of the live MG-869 spec folder cannot hide NO-START.
string(JSON doc SET "${doc}" features 868 spec_path [["specs/000-mg-838-planted-no-start"]])
file(WRITE "${CASE_DIR}/before.json" "${doc}")
string(JSON doc SET "${doc}" features 835 state [["pending"]])
string(JSON doc SET "${doc}" features 326 attempts 7)
string(JSON doc SET "${doc}" features 868 state [["in_progress"]])
