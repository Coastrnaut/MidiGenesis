# governance.r8_status_accounting (MG-1001, R8F01-AC06, research QA item 2): the evidence report of a ledger copy
# with a superseded passed feature, a retired feature and a blocked feature shows each feature's own state labelled
# original, the successor and its state, the retirement reason, the summary rows and the Round 6 row note; `set pass`
# of the retired feature is refused; an unknown or self successor and an empty retirement reason are refused.
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>
# Lead correction (batch-gate records of 2026-12-11): MG-1000/1002 are now recorded pass in the live ledger, so the copy
# reopens them (reopen_on_copy, state pending on the copy only) before the planted writes; every assertion is unchanged.
cmake_minimum_required(VERSION 3.28)
set(DRIVER status_accounting.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")

set(L "${SCRATCH}/ledger.json")
_lg_copy_live("${L}")
reopen_on_copy("${L}" MG-1000 MG-1002)
# Lead correction (owner decisions 297-299, 2026-12-19): the live ledger now has superseded and retired features of its
# own, so the summary rows are checked as the live count plus the one planted feature.
_lg_run("${L}" -- evidence --stdout)
_lg_check("baseline evidence exit 0" "rc EQUAL 0")
set(_sup0 0)
set(_ret0 0)
if(out MATCHES "\\| features superseded \\| ([0-9]+) \\|")
  set(_sup0 "${CMAKE_MATCH_1}")
endif()
if(out MATCHES "\\| features retired \\| ([0-9]+) \\|")
  set(_ret0 "${CMAKE_MATCH_1}")
endif()
math(EXPR _sup1 "${_sup0} + 1")
math(EXPR _ret1 "${_ret0} + 1")
file(READ "${L}" J)
_lg_feature_index("${J}" MG-001 IA)
_lg_feature_index("${J}" MG-1002 IR)
_lg_feature_index("${J}" MG-1000 IS)
string(JSON SA GET "${J}" features ${IA} state)
_lg_check("MG-001 is an original pass (fixture premise)" "\"${SA}\" STREQUAL \"pass\"")
string(JSON J SET "${J}" features ${IA} successor "\"MG-1000\"")
string(JSON J SET "${J}" features ${IR} retired "\"folded into MG-1001 (planted)\"")
file(WRITE "${L}" "${J}")

_lg_run("${L}" -- evidence --stdout)
_lg_check("evidence exit 0" "rc EQUAL 0")
_lg_has("accounting table header" "| ID | Feature | Own state | Successor | Retirement |")
_lg_has("original pass with successor and its state" "| pass (original) | MG-1000 (pending) | - |")
_lg_has("retired row" "| pending (original) | - | retired: folded into MG-1001 (planted) |")
_lg_has("summary superseded" "| features superseded | ${_sup1} |")
_lg_has("summary retired" "| features retired | ${_ret1} |")
_lg_has("Round 6 row note" "Round 6 row: Round 7 ran as the Round 6 amendment round7pre1206 and has no ledger round block; its ids are counted in this row.")
string(REGEX MATCH "\\| features pass \\| ([0-9]+) \\|" _m "${out}")
set(_pass_with "${CMAKE_MATCH_1}")

# retired is never newly passed
_lg_run("${L}" -- set MG-1002 pass)
_lg_check("retired set pass exit 1" "NOT rc EQUAL 0")
_lg_has("retired set pass refused" "REFUSED MG-1002: retired features are never newly passed (folded into MG-1001 (planted))")
_lg_run("${L}" -- evidence --stdout)
string(REGEX MATCH "\\| features pass \\| ([0-9]+) \\|" _m "${out}")
_lg_check("pass count unchanged after the refusal" "\"${CMAKE_MATCH_1}\" STREQUAL \"${_pass_with}\"")

# invalid accounting fields
string(JSON J2 SET "${J}" features ${IA} successor "\"MG-9999\"")
string(JSON J2 SET "${J2}" features ${IS} successor "\"MG-1000\"")
string(JSON J2 SET "${J2}" features ${IR} retired "\"  \"")
file(WRITE "${L}" "${J2}")
_lg_run("${L}" -- validate)
_lg_has("unknown successor refused" "MG-001: successor MG-9999 is unknown")
_lg_has("self successor refused" "MG-1000: successor MG-1000 is the feature itself")
_lg_has("empty retirement reason refused" "MG-1002: retired needs a reason")

_lg_finish()
