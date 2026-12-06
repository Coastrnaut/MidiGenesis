# governance.r6_ledger_cpp_negative (MG-837, R6-261; MG-870): the checks that must fail do fail.
#  1. the fixture harness (ledger_cases.cmake) reports DIFFERENT, names the case and exits non-zero when the ledger
#     copy is perturbed after the case (a planted fake pass on the real ledger);
#  2. the harness rejects a case whose expected message mg_ledger never prints, and a case without a fixture (it never
#     records one by itself);
#  3. a round trip of a file that is not in the writer's form changes it (the comparison is not vacuous);
#  4. usage errors exit 2; an invalid-JSON ledger makes `validate` exit 1 with nothing on stdout and leaves the file;
#  5. portability scan: no Windows-only headers or shells in tools/ledger, the CMake module or tests/ledger_cpp.
# Until MG-870 cases 1, 2 and 4 also ran the retired Python ledger tool (parity record:
# specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md). cmake -P; CMake only (portable rule).
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DLEDGER_REV=<pinned commit of the fixtures>]
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "negative.cmake: -D${_v}= is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
set(_here "${CMAKE_CURRENT_LIST_DIR}")
set(_fail "")
set(_rev "")
if(DEFINED LEDGER_REV)
    set(_rev "${LEDGER_REV}")
endif()

# 1 + 2: the harness itself
function(_mg_harness name case perturb must_match)
    set(args "-DMG_LEDGER=${MG_LEDGER}" "-DREPO=${REPO}" "-DSCRATCH=${SCRATCH}/${name}" "-DEXPECTED=${_here}/expected"
        "-DLEDGER_REV=${_rev}" "-DCASES=${case}")
    if(NOT perturb STREQUAL "")
        list(APPEND args "-DPERTURB=${perturb}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" ${args} -P "${_here}/ledger_cases.cmake"
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 250)
    if(rc EQUAL 0)
        set(_fail ${_fail} "${name}: the harness passed a case it must reject" PARENT_SCOPE)
        return()
    endif()
    string(FIND "${out}${err}" "${must_match}" pos)
    if(pos EQUAL -1)
        set(_fail ${_fail} "${name}: harness failed without the expected report '${must_match}'" PARENT_SCOPE)
        return()
    endif()
    message(STATUS "OK ${name}: harness rejected the case (${must_match})")
endfunction()
_mg_harness(perturbed "${_here}/cases/validate/00-real.cmake" "${_here}/cases/perturb/01-fake-pass.cmake"
    "CASE validate/00-real: DIFFERENT exit 1, case expects 0")
_mg_harness(expect_missing "${_here}/cases/negative/expect-missing.cmake" ""
    "expected text not in stdout: MG-000: this message does not exist")
_mg_harness(fixture_missing "${_here}/cases/negative/expect-missing.cmake" ""
    "no fixture ")
if(EXISTS "${_here}/expected/negative")
    list(APPEND _fail "fixture_missing: the harness wrote a fixture without RECORD=ON")
endif()

# 3: a round trip of a non-canonical file must change it
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_LEDGER=${MG_LEDGER}" "-DREPO=${REPO}" "-DSCRATCH=${SCRATCH}/compact"
        "-DINPUT=${_here}/fixtures/compact.json" -DEXPECT_DIFFERENT=ON -P "${_here}/roundtrip.cmake"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
if(NOT rc EQUAL 0)
    list(APPEND _fail "compact: roundtrip.cmake EXPECT_DIFFERENT failed: ${out}${err}")
else()
    message(STATUS "OK compact: the round trip rewrote the compact file")
endif()

# 4: usage and load errors
function(_mg_expect name want_rc want_empty_stdout)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc OUTPUT_VARIABLE out
        ERROR_VARIABLE err TIMEOUT 120)
    if(NOT rc STREQUAL want_rc)
        set(_fail ${_fail} "${name}: exit ${rc}, expected ${want_rc} (${err})" PARENT_SCOPE)
        return()
    endif()
    if(want_empty_stdout AND NOT out STREQUAL "")
        set(_fail ${_fail} "${name}: stdout not empty: ${out}" PARENT_SCOPE)
        return()
    endif()
    message(STATUS "OK ${name}: exit ${rc}")
endfunction()
_mg_expect(no_command 2 ON "${MG_LEDGER}")
_mg_expect(unknown_command 2 ON "${MG_LEDGER}" --root "${REPO}" frobnicate)
_mg_expect(unknown_option 2 ON "${MG_LEDGER}" --bogus validate)
_mg_expect(validate_extra_arg 2 ON "${MG_LEDGER}" --root "${REPO}" validate extra)
_mg_expect(roundtrip_one_arg 2 ON "${MG_LEDGER}" roundtrip "${_here}/fixtures/compact.json")
# MG-838: usage errors of the writing commands exit 2 with nothing on stdout (nothing is written: each is refused
# before the ledger is read); MG-870 adds current, real and summary
set(_run "${MG_LEDGER}" --root "${REPO}")
_mg_expect(record_one_arg 2 ON ${_run} record MG-838)
_mg_expect(set_no_state 2 ON ${_run} set MG-838)
_mg_expect(wording_no_note 2 ON ${_run} wording MG-838)
_mg_expect(lint_before_and_base 2 ON ${_run} lint --before x.json --base HEAD)
_mg_expect(lint_from_not_int 2 ON ${_run} lint --from six)
_mg_expect(extend_no_round 2 ON ${_run} extend)
_mg_expect(extend_write_and_check 2 ON ${_run} extend --round 6 --write-manifest --check-manifest)
_mg_expect(current_no_id 2 ON ${_run} current)
_mg_expect(current_extra_arg 2 ON ${_run} current MG-838 MG-839)
_mg_expect(real_no_state 2 ON ${_run} real MG-063)
_mg_expect(real_unknown_option 2 ON ${_run} real MG-063 pass --bogus x)
_mg_expect(summary_extra_arg 2 ON ${_run} summary extra)
set(_bad "${SCRATCH}/invalid/ledger.json")
file(WRITE "${_bad}" "{\"features\": [1, 2,]}\n")
file(SHA256 "${_bad}" _bad_before)
_mg_expect(invalid_json_validate 1 ON "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${_bad}" "${MG_LEDGER}" --root "${REPO}"
    validate)
_mg_expect(invalid_json_current 1 ON "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${_bad}" "${MG_LEDGER}" --root "${REPO}"
    current MG-838)
_mg_expect(invalid_json_roundtrip 1 ON "${MG_LEDGER}" roundtrip "${_bad}" "${SCRATCH}/invalid/out.json")
file(SHA256 "${_bad}" _bad_after)
if(NOT _bad_before STREQUAL _bad_after)
    list(APPEND _fail "invalid_json: the invalid ledger was changed")
endif()
if(EXISTS "${SCRATCH}/invalid/out.json")
    list(APPEND _fail "invalid_json_roundtrip: an output file was written for an invalid input")
endif()

# 5: portability scan. The patterns are assembled from pieces so this file does not match itself.
set(_w "windows")
set(_w32 "Win32")
set(_patterns "${_w}\\.h" "objbase\\.h" "comdef\\.h" "cmd[ ./]+[cC] " "cmd\\.exe" "power[s]hell" "${_w32} API")
file(GLOB_RECURSE _files "${REPO}/tools/ledger/*" "${REPO}/tests/ledger_cpp/*.cmake" "${REPO}/tests/ledger_cpp/*.txt")
list(APPEND _files "${REPO}/cmake/MidiGenesisLedger.cmake")
foreach(_f IN LISTS _files)
    file(READ "${_f}" _t)
    foreach(_p IN LISTS _patterns)
        string(REGEX MATCH "${_p}" _m "${_t}")
        if(NOT _m STREQUAL "")
            list(APPEND _fail "portability: ${_f} contains '${_m}'")
        endif()
    endforeach()
endforeach()
list(LENGTH _files _nfiles)
message(STATUS "OK portability scan over ${_nfiles} file(s)")

if(_fail)
    list(JOIN _fail "\n  " _msg)
    message(FATAL_ERROR "negative.cmake: failures:\n  ${_msg}")
endif()
message(STATUS "negative.cmake: all negative checks behave")
