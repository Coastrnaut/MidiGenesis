# governance.r8_later_id_ordering (MG-1001, research QA item 3): the scheduler/premerge refuses to record or
# merge-check a feature before each named later-id ordering predecessor, whatever the id order. The live plan's 17
# entries parse; validate on a copy of the live ledger reports no ordering error (16 enforced, the MG-1043 soft edge
# that would close a cycle with MG-1078 not enforced, FR-016); planted: MG-1004 before MG-1005 refused at `set pass`
# and at `premerge check`, accepted once MG-1005 passes; unknown, self and hard-cycle ordering ids refused.
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>
# Lead correction (G-R8-7 records, 2026-12-11): MG-1005 are now recorded pass in the live ledger, so the copy reopens
# them (_r8_reopen_on_copy, state pending on the copy only) before the planted writes; every assertion is unchanged.
cmake_minimum_required(VERSION 3.28)
set(DRIVER later_id.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")
set(K "Later-id ordering (kept out of the Dependency line):")

# the live plan: 17 entries carry the ordering text
file(READ "${REPO}/docs/lab/engineering/rounds/round8/round8-plan.md" _plan)
string(REGEX MATCHALL "Later-id ordering \\(kept out of the Dependency line\\): MG-[0-9]+" _m "${_plan}")
list(LENGTH _m _nm)
_r8_check("live plan has 17 later-id ordering entries" "_nm EQUAL 17")
unset(_plan)

# validate a copy of the live ledger: no ordering error
set(L "${SCRATCH}/live/ledger.json")
_r8_copy_live("${L}")
_r8_run("${L}" -- validate)
_r8_lacks("live ledger: no ordering error" "later-id ordering")
_r8_lacks("live ledger: soft MG-1043 edge is not a cycle" "MG-1043: later-id ordering cycle")

_r8_reopen_on_copy("${L}" MG-1005)
file(READ "${L}" J)
_r8_feature_index("${J}" MG-1004 I4)
_r8_feature_index("${J}" MG-1005 I5)
_r8_feature_index("${J}" MG-1001 I1)
_r8_feature_index("${J}" MG-1000 I0)
_r8_feature_index("${J}" MG-1003 I3)
string(JSON S4 GET "${J}" features ${I4} scope)
string(FIND "${S4}" "${K} MG-1005" _p)
_r8_check("MG-1004 scope names MG-1005" "NOT _p EQUAL -1")

# set MG-1004 pass while MG-1005 is pending: refused naming MG-1005
set(P "${SCRATCH}/planted/ledger.json")
_r8_copy_live("${P}")
_r8_reopen_on_copy("${P}" MG-1005)
_r8_run("${P}" -- set MG-1004 pass)
_r8_check("MG-1004 pass before MG-1005 exit 1" "NOT rc EQUAL 0")
_r8_has("MG-1004 refused naming MG-1005" "MG-1004: pass before later-id ordering predecessor MG-1005 passed")
_r8_run("${P}" -- premerge check --branch HEAD --base HEAD --repo "${REPO}" --ledger "${P}" --feature MG-1004)
_r8_check("premerge MG-1004 exit 1" "NOT rc EQUAL 0")
_r8_has("premerge ORDER finding" "ORDER MG-1004 MG-1005 (later-id ordering predecessor not passed)")

# MG-1005 passed (planted on the copy): the ordering refusal and the ORDER finding are gone
string(JSON J2 SET "${J}" features ${I5} state "\"pass\"")
file(WRITE "${P}" "${J2}")
_r8_run("${P}" -- set MG-1004 pass)
_r8_lacks("MG-1004 after MG-1005 passed: no ordering refusal" "later-id ordering predecessor MG-1005")
_r8_run("${P}" -- premerge check --branch HEAD --base HEAD --repo "${REPO}" --ledger "${P}" --feature MG-1004)
_r8_lacks("premerge after MG-1005 passed: no ORDER" "ORDER MG-1004")

# unknown and self ordering ids
string(JSON J3 SET "${J}" features ${I1} scope "\"x. ${K} MG-9999\"")
string(JSON J3 SET "${J3}" features ${I0} scope "\"x. ${K} MG-1000\"")
file(WRITE "${P}" "${J3}")
_r8_run("${P}" -- validate)
_r8_has("unknown ordering id refused" "MG-1001: later-id ordering predecessor MG-9999 unknown")
_r8_has("self ordering id refused" "MG-1000: later-id ordering predecessor MG-1000 is the feature itself")

# hard cycle: MG-1001 ordered after MG-1003 while MG-1003 lists MG-1001 as a predecessor (live ledger)
string(JSON _p3 GET "${J}" features ${I3} predecessors)
string(FIND "${_p3}" "MG-1001" _has)
_r8_check("MG-1003 depends on MG-1001 (fixture premise)" "NOT _has EQUAL -1")
string(JSON J4 SET "${J}" features ${I1} scope "\"x. ${K} MG-1003\"")
file(WRITE "${P}" "${J4}")
_r8_run("${P}" -- validate)
_r8_has("hard cycle refused" "MG-1001: later-id ordering cycle through MG-1003")
# the same edge marked soft is not enforced and not a cycle (FR-016)
string(JSON J5 SET "${J}" features ${I1} scope "\"Draft predecessors: MG-1003 (soft: planted). ${K} MG-1003\"")
file(WRITE "${P}" "${J5}")
_r8_run("${P}" -- validate)
_r8_lacks("soft edge closing a cycle is accepted" "MG-1001: later-id ordering")

_r8_finish()
