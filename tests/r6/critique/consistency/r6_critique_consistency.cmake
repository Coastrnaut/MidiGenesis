# MG-749 (R6-162) cli.r6_critique_consistency: `midigenesis_ws studio critique consistency` through the executable
# (cmake -P, offline):
#  - an plan item 004 song with --seeds 1,2: exit 0, outcome measured, one pair, repeat identity true, mock label mock, cost 0;
#  - two runs give a byte-identical result (the envelope's revision id is per run);
#  - one seed, a bad seed, a duplicate seed, no input: exit 2 (studio.usage.critique_consistency); positional words and
#    a non-MGL input: exit 2 from the studio's shared checks (studio.usage.params, studio.usage.input_format).
# Inputs: -DWS= -DREPO=<source root> -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(run_cc out_var rc_var)
    execute_process(COMMAND "${WS}" studio critique consistency ${ARGN} --json OUTPUT_VARIABLE _out ERROR_VARIABLE _err
                    RESULT_VARIABLE _rc WORKING_DIRECTORY "${WORK}")
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

macro(expect_usage label want)
    run_cc(_o _rc ${ARGN})
    string(JSON _code ERROR_VARIABLE _e GET "${_o}" error code)
    if(NOT _rc EQUAL 2 OR _e OR NOT _code STREQUAL "${want}")
        fail("${label}: exit ${_rc}, code '${_code}': ${_o}")
    endif()
endmacro()

set(_song "${REPO}/tests/fixtures/r6/main/songs/main-01.mgl")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

run_cc(_a _ra --input "${_song}" --seeds 1,2)
run_cc(_b _rb --input "${_song}" --seeds 1,2)
string(JSON _out ERROR_VARIABLE _e GET "${_a}" result outcome)
string(JSON _np ERROR_VARIABLE _e2 LENGTH "${_a}" result pairs)
string(JSON _ri ERROR_VARIABLE _e3 GET "${_a}" result repeat_identity identical)
string(JSON _ml ERROR_VARIABLE _e4 GET "${_a}" result mock label)
string(JSON _mc ERROR_VARIABLE _e5 GET "${_a}" result mock cost_usd)
string(JSON _un ERROR_VARIABLE _e6 GET "${_a}" result totals unchanged)
if(NOT _ra EQUAL 0 OR NOT _out STREQUAL "measured" OR NOT _np EQUAL 1 OR NOT _ri STREQUAL "ON" OR NOT _ml STREQUAL "mock" OR NOT _mc EQUAL 0 OR _e6)
    fail("measured run: exit ${_ra}, outcome '${_out}', pairs ${_np}, repeat identical '${_ri}', mock '${_ml}' cost ${_mc}, unchanged '${_un}': ${_a}")
endif()
string(JSON _version ERROR_VARIABLE _ev GET "${_a}" result checker_version)  # MG-4291: the mock maps hold labels
if(_ev OR NOT _version STREQUAL "2")
    fail("measured run: checker version '${_version}', want 2")
endif()
string(JSON _ares ERROR_VARIABLE _e7 GET "${_a}" result)
string(JSON _bres ERROR_VARIABLE _e8 GET "${_b}" result)
if(_e7 OR _e8 OR NOT _ares STREQUAL _bres)
    fail("two runs differ")
endif()

expect_usage("one seed" studio.usage.critique_consistency --input "${_song}" --seeds 7)
expect_usage("bad seed" studio.usage.critique_consistency --input "${_song}" --seeds 1,x)
expect_usage("duplicate seed" studio.usage.critique_consistency --input "${_song}" --seeds 3,3)
expect_usage("positional words" studio.usage.params extra --input "${_song}" --seeds 1,2)
expect_usage("no input" studio.usage.critique_consistency)
# A file of no song format (MG-3545 made .txt a song text, which the import reads first).
file(WRITE "${WORK}/song.abc" "MGL 1\n")
expect_usage("non-MGL input" studio.usage.input_format --input "${WORK}/song.abc" --seeds 1,2)

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.r6_critique_consistency: ${_failures} failure(s)")
endif()
message("cli.r6_critique_consistency: OK")
