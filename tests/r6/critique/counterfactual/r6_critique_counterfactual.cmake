# MG-748 (R6-161) cli.r6_critique_counterfactual: `midigenesis_ws studio critique counterfactual` through the
# executable (cmake -P, offline):
#  - one class and size on an plan item 004 song: exit 0, outcome scored, mapping_sha256 equals the committed table's sha256,
#    one scored pair with every requested arm, cost 0, the mock arm labelled mock;
#  - two runs give a byte-identical result (the envelope's revision id is per run);
#  - a short song (4 bars) with size 8: exit 0, outcome incomplete, the pair skipped with reason too_short;
#  - unknown class, size or arm, no song: exit 2 (studio.usage.critique_counterfactual); positional words: exit 2 from
#    the studio's shared params check (studio.usage.params);
#  - a changed mapping table: exit 5 (studio.validation.mapping_changed); a missing mapping file: exit 3 (studio.io.mapping).
# Inputs: -DWS= -DREPO=<source root> -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(run_cf out_var rc_var)
    execute_process(COMMAND "${WS}" studio critique counterfactual ${ARGN} --json OUTPUT_VARIABLE _out ERROR_VARIABLE _err
                    RESULT_VARIABLE _rc WORKING_DIRECTORY "${WORK}")
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

macro(expect_error want code label)
    run_cf(_o _rc ${ARGN})
    if(NOT _rc EQUAL ${want})
        fail("${label}: exit ${_rc}, want ${want}: ${_o}")
    else()
        string(JSON _code ERROR_VARIABLE _e GET "${_o}" error code)
        if(_e OR NOT _code STREQUAL "${code}")
            fail("${label}: error code '${_code}', want ${code}")
        endif()
    endif()
endmacro()

set(_dir "${REPO}/tests/r6/critique/counterfactual")
set(_song "${REPO}/tests/fixtures/r6/main/songs/main-01.mgl")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(READ "${_dir}/mapping.json" _map)
string(REPLACE "\r\n" "\n" _map "${_map}")
string(SHA256 _map_sha "${_map}")

# ---- one class, one size, twice ----
run_cf(_a _ra --input "${_song}" --classes leap_insertion --sizes 2 --song-id main-01 --seed 20261203)
run_cf(_b _rb --input "${_song}" --classes leap_insertion --sizes 2 --song-id main-01 --seed 20261203)
string(JSON _out ERROR_VARIABLE _e GET "${_a}" result outcome)
string(JSON _sha ERROR_VARIABLE _e2 GET "${_a}" result mapping_sha256)
string(JSON _np ERROR_VARIABLE _e3 LENGTH "${_a}" result pairs)
string(JSON _st ERROR_VARIABLE _e4 GET "${_a}" result pairs 0 status)
string(JSON _ml ERROR_VARIABLE _e5 GET "${_a}" result pairs 0 arms mock label)
string(JSON _cost ERROR_VARIABLE _e6 GET "${_a}" result cost_usd)
string(JSON _na ERROR_VARIABLE _e7 LENGTH "${_a}" result summaries)
if(NOT _ra EQUAL 0 OR NOT _out STREQUAL "scored" OR NOT _sha STREQUAL "${_map_sha}" OR NOT _np EQUAL 1 OR NOT _st STREQUAL "scored"
   OR NOT _ml STREQUAL "mock" OR NOT _cost EQUAL 0 OR NOT _na EQUAL 6)
    fail("scored run: exit ${_ra}, outcome '${_out}', sha '${_sha}' (want ${_map_sha}), pairs ${_np}, status '${_st}', mock label '${_ml}', cost ${_cost}, summaries ${_na}: ${_a}")
endif()
string(JSON _ares ERROR_VARIABLE _e8 GET "${_a}" result)
string(JSON _bres ERROR_VARIABLE _e9 GET "${_b}" result)
if(_e8 OR _e9 OR NOT _ares STREQUAL _bres)
    fail("two runs differ")
endif()

# ---- a short song: incomplete ----
file(WRITE "${WORK}/short.mgl" "MGL 1\nCOMPOSITION \"Short\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE }\nHARMONY main { C | G | Am | F }\nTRACK LEAD { ROLE LEAD; REGISTER C4..C6; FOLLOW HARMONY }\n")
run_cf(_s _rs --input "${WORK}/short.mgl" --classes flattened_velocity --sizes 8 --arms critic@0.15)
string(JSON _so ERROR_VARIABLE _e GET "${_s}" result outcome)
string(JSON _sr ERROR_VARIABLE _e2 GET "${_s}" result pairs 0 reason)
if(NOT _rs EQUAL 0 OR NOT _so STREQUAL "incomplete" OR NOT _sr STREQUAL "too_short")
    fail("short song: exit ${_rs}, outcome '${_so}', reason '${_sr}': ${_s}")
endif()

# ---- usage errors ----
expect_error(2 studio.usage.critique_counterfactual "unknown class" --input "${_song}" --classes wrong_class)
expect_error(2 studio.usage.critique_counterfactual "unknown size" --input "${_song}" --sizes 3)
expect_error(2 studio.usage.critique_counterfactual "unknown arm" --input "${_song}" --arms oracle)
expect_error(2 studio.usage.params "positional words" extra --input "${_song}")
expect_error(2 studio.usage.critique_counterfactual "no song")

# ---- mapping ----
string(REPLACE "0.30" "0.25" _changed "${_map}")
file(WRITE "${WORK}/changed-mapping.json" "${_changed}")
expect_error(5 studio.validation.mapping_changed "changed mapping" --input "${_song}" --classes leap_insertion --sizes 2 --mapping "${WORK}/changed-mapping.json")
expect_error(3 studio.io.mapping "missing mapping" --input "${_song}" --mapping "${WORK}/missing.json")

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.r6_critique_counterfactual: ${_failures} failure(s)")
endif()
message("cli.r6_critique_counterfactual: OK")
