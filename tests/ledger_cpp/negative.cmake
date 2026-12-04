# governance.r6_ledger_cpp_negative (MG-837, R6-261): the checks that must fail do fail.
#  1. the harness reports DIFFERENT, names the case and exits non-zero when the mg_ledger copy is perturbed;
#  2. the harness rejects a case whose expected message ledger.py never prints;
#  3. a round trip of a file that is not in the writer's form changes it (the comparison is not vacuous);
#  4. usage errors exit 2; an invalid-JSON ledger makes `validate` exit 1 with nothing on stdout and leaves the file;
#  5. portability scan: no Windows-only headers or shells in tools/ledger, the CMake module or tests/ledger_cpp.
#  MG-838 adds the usage errors of record, set, wording, lint and extend (both tools) and scans the .py wrapper.
# cmake -P; CMake only (portable rule, owner 2026-12-04).
#   -DMG_LEDGER=<exe> -DPYTHON=<python> -DREPO=<repo> -DSCRATCH=<dir>
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER PYTHON REPO SCRATCH)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "negative.cmake: -D${_v}= is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
set(_here "${CMAKE_CURRENT_LIST_DIR}")
set(_fail "")

# 1 + 2: the harness itself
function(_mg_harness name case perturb must_match)
    set(args "-DMG_LEDGER=${MG_LEDGER}" "-DPYTHON=${PYTHON}" "-DREPO=${REPO}" "-DSCRATCH=${SCRATCH}/${name}"
        "-DCOMMAND=validate" "-DCASES=${case}")
    if(NOT perturb STREQUAL "")
        list(APPEND args "-DPERTURB_CPP=${perturb}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" ${args} -P "${_here}/ledger_diff.cmake"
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
    "CASE 00-real: DIFFERENT exit code py=0 cpp=1")
_mg_harness(expect_missing "${_here}/cases/negative/expect-missing.cmake" ""
    "expected text not in ledger.py stdout")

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
# MG-838: usage errors of the writing commands exit 2 with nothing on stdout in both tools (nothing is written:
# each is refused before the ledger is read)
foreach(_tool cpp py)
    if(_tool STREQUAL "cpp")
        set(_run "${MG_LEDGER}" --root "${REPO}")
    else()
        set(_run "${PYTHON}" -I "${REPO}/scripts/ledger.py")
    endif()
    _mg_expect(record_one_arg_${_tool} 2 ON ${_run} record MG-838)
    _mg_expect(set_no_state_${_tool} 2 ON ${_run} set MG-838)
    _mg_expect(wording_no_note_${_tool} 2 ON ${_run} wording MG-838)
    _mg_expect(lint_before_and_base_${_tool} 2 ON ${_run} lint --before x.json --base HEAD)
    _mg_expect(lint_from_not_int_${_tool} 2 ON ${_run} lint --from six)
    _mg_expect(extend_no_round_${_tool} 2 ON ${_run} extend)
    _mg_expect(extend_write_and_check_${_tool} 2 ON ${_run} extend --round 6 --write-manifest --check-manifest)
endforeach()
set(_bad "${SCRATCH}/invalid/ledger.json")
file(WRITE "${_bad}" "{\"features\": [1, 2,]}\n")
file(SHA256 "${_bad}" _bad_before)
_mg_expect(invalid_json_validate 1 ON "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${_bad}" "${MG_LEDGER}" --root "${REPO}"
    validate)
_mg_expect(invalid_json_python 1 ON "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${_bad}" "${PYTHON}" -I
    "${REPO}/scripts/ledger.py" validate)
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
file(GLOB_RECURSE _files "${REPO}/tools/ledger/*" "${REPO}/tests/ledger_cpp/*.cmake" "${REPO}/tests/ledger_cpp/*.txt"
    "${REPO}/tests/ledger_cpp/*.py")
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
