# governance.r8_ledger_roundtrip (MG-1001, R8F01-AC01): an old ledger (the one at round6.baseline_revision, read from
# git; a fatal error when git show fails) roundtrips byte-identically through `mg_ledger roundtrip`; an independent
# reader (CMake's string(JSON EQUAL), not the ledger tool's code) finds every id, state, evidence entry and
# predecessor unchanged; planted unknown state and dangling predecessor copies are refused naming the record.
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
set(DRIVER roundtrip_old.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")

file(READ "${REPO}/.autonomy/ledger.json" _live)
string(JSON _rev GET "${_live}" round6 baseline_revision)
unset(_live)
set(OLD "${SCRATCH}/old-ledger.json")
execute_process(COMMAND git -C "${REPO}" show "${_rev}:.autonomy/ledger.json" OUTPUT_FILE "${OLD}"
    RESULT_VARIABLE _grc ERROR_VARIABLE _gerr)
if(NOT _grc EQUAL 0)
    message(FATAL_ERROR "${DRIVER}: git show ${_rev}:.autonomy/ledger.json failed: ${_gerr}")
endif()
file(SHA256 "${OLD}" _old_sha)
message(STATUS "old ledger ${_rev}: SHA-256 ${_old_sha}")

# 1 roundtrip: bytes and an independent semantic comparison
_r8_run("${OLD}" -- roundtrip "${OLD}" "${SCRATCH}/out.json")
_r8_check("roundtrip exit 0" "rc EQUAL 0")
file(SHA256 "${SCRATCH}/out.json" _out_sha)
_r8_check("roundtrip byte-identical" "\"${_out_sha}\" STREQUAL \"${_old_sha}\"")
file(READ "${OLD}" _a)
file(READ "${SCRATCH}/out.json" _b)
string(JSON _same EQUAL "${_a}" "${_b}")
_r8_check("independent reader: documents equal" "_same")
string(JSON _na LENGTH "${_a}" features)
string(JSON _nb LENGTH "${_b}" features)
_r8_check("independent reader: same record count" "_na EQUAL _nb AND _na GREATER 600")
set(_kinds "")
foreach(_i 0 100 300 500 642)
    foreach(_k id state predecessors)
        string(JSON _va GET "${_a}" features ${_i} ${_k})
        string(JSON _vb GET "${_b}" features ${_i} ${_k})
        set(_same_k OFF)
        if(_va STREQUAL _vb)
            set(_same_k ON)
        endif()
        _r8_check("record ${_i} ${_k} unchanged" "_same_k")
    endforeach()
    string(JSON _st GET "${_a}" features ${_i} state)
    list(APPEND _kinds "${_st}")
endforeach()
message(STATUS "sampled states: ${_kinds}")

# 2 unknown state refused naming the record
string(JSON _id5 GET "${_a}" features 5 id)
string(JSON _bad SET "${_a}" features 5 state "\"retired_maybe\"")
file(WRITE "${SCRATCH}/bad-state.json" "${_bad}")
_r8_run("${SCRATCH}/bad-state.json" -- validate)
_r8_check("unknown state exit 1" "NOT rc EQUAL 0")
_r8_has("unknown state names the record" "${_id5}: invalid state retired_maybe")

# 3 dangling predecessor refused naming the record and the predecessor
string(JSON _id10 GET "${_a}" features 10 id)
string(JSON _bad SET "${_a}" features 10 predecessors "[\"MG-990\"]")
file(WRITE "${SCRATCH}/bad-pred.json" "${_bad}")
_r8_run("${SCRATCH}/bad-pred.json" -- validate)
_r8_check("dangling predecessor exit 1" "NOT rc EQUAL 0")
_r8_has("dangling predecessor names both" "${_id10}: predecessor MG-990 unknown")

_r8_finish()
