# MG-2304 backlog.r8_031.ac03: `studio screen --tracks/--features` through the real executable (cmake -P, offline).
# copy-song.mgl: Bass plays the reference line two octaves down, Lead is original, Drums unpitched.
#  - all_voice unrestricted: hit; --tracks Lead: clear; --tracks Bass --features contour: hit with only the contour entry,
#    restricted_to {tracks [Bass], features [contour]} (the references stay whole, PF-3);
#  - refusals (exit 5, studio.validation.source with the engine code in brackets): --tracks Nope [screen.unknown_track],
#    Drums [screen.no_pitched_track], "" and Bass,Bass [screen.tracks], --features pitch [screen.features],
#    --features contour in top mode [screen.features_mode] (PF-5);
#  - unrestricted results have no restricted_to (PF-4); with -DGOLDEN=<file> the unrestricted all_voice result equals it
#    (recorded once with the binary before this change; -DUPDATE=1 writes it).
# Inputs: -DWS=<midigenesis_ws> -DFIXTURES=<tests/fixtures/mg2304> -DWORK=<dir> [-DGOLDEN=<file>] [-DUPDATE=1]
cmake_minimum_required(VERSION 3.25)
foreach(_v WS FIXTURES WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "mg2304_screen: pass -D${_v}=...")
    endif()
endforeach()
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
function(screen out_var rc_var)
    execute_process(COMMAND "${WS}" studio screen --references "${FIXTURES}/refs.json" --score "${FIXTURES}/copy-song.mgl"
                            --clock 2026-01-01T00:00:00Z --seed 1 ${ARGN} --json
                    WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# ---- unrestricted ----
screen(_all rc --mode all_voice)
string(JSON _o ERROR_VARIABLE _e GET "${_all}" result outcome)
string(JSON _rt ERROR_VARIABLE _none GET "${_all}" result restricted_to)
if(NOT rc EQUAL 0 OR NOT _o STREQUAL "hit" OR NOT _none)
    fail("all_voice unrestricted: exit ${rc}, outcome '${_o}', restricted_to present: ${_rt}")
endif()
screen(_top rc)
string(JSON _rt ERROR_VARIABLE _none GET "${_top}" result restricted_to)
if(NOT rc EQUAL 0 OR NOT _none)
    fail("top unrestricted: exit ${rc}, restricted_to present")
endif()
if(GOLDEN)
    if(UPDATE)
        file(WRITE "${GOLDEN}" "${_all}")
    elseif(NOT EXISTS "${GOLDEN}")
        fail("the golden ${GOLDEN} is missing: record it with -DUPDATE=1 from the build before this change")
    else()
        file(READ "${GOLDEN}" _golden)
        string(REPLACE "\r\n" "\n" _golden "${_golden}")
        if(NOT _all STREQUAL _golden)
            fail("all_voice unrestricted differs from the golden recorded before the change")
        endif()
    endif()
endif()

# ---- Lead alone: clear ----
screen(_lead rc --mode all_voice --tracks Lead)
string(JSON _o ERROR_VARIABLE _e GET "${_lead}" result outcome)
string(JSON _t0 ERROR_VARIABLE _e GET "${_lead}" result restricted_to tracks 0)
string(JSON _nt ERROR_VARIABLE _e LENGTH "${_lead}" result restricted_to tracks)
string(JSON _nf ERROR_VARIABLE _e LENGTH "${_lead}" result restricted_to features)
if(NOT rc EQUAL 0 OR NOT _o STREQUAL "clear" OR NOT _t0 STREQUAL "Lead" OR NOT _nt EQUAL 1 OR NOT _nf EQUAL 0)
    fail("--tracks Lead: exit ${rc}, outcome '${_o}', restricted_to tracks [${_t0}] (${_nt}), features ${_nf}")
endif()

# ---- Bass, contour only: hit, one representation ----
screen(_bass rc --mode all_voice --tracks Bass --features contour)
string(JSON _o ERROR_VARIABLE _e GET "${_bass}" result outcome)
string(JSON _nr ERROR_VARIABLE _e LENGTH "${_bass}" result representations)
string(JSON _r0 ERROR_VARIABLE _e GET "${_bass}" result representations 0 representation)
string(JSON _f0 ERROR_VARIABLE _e GET "${_bass}" result restricted_to features 0)
string(JSON _t0 ERROR_VARIABLE _e GET "${_bass}" result restricted_to tracks 0)
if(NOT rc EQUAL 0 OR NOT _o STREQUAL "hit" OR NOT _nr EQUAL 1 OR NOT _r0 STREQUAL "contour" OR NOT _f0 STREQUAL "contour" OR NOT _t0 STREQUAL "Bass")
    fail("--tracks Bass --features contour: exit ${rc}, outcome '${_o}', ${_nr} representation(s) [${_r0}], restricted_to [${_t0}] [${_f0}]")
endif()

# ---- refusals ----
set(_cases
    "screen.unknown_track|--mode|all_voice|--tracks|Nope"
    "screen.no_pitched_track|--mode|all_voice|--tracks|Drums"
    "screen.tracks|--mode|all_voice|--tracks|Bass,Bass"
    "screen.features|--mode|all_voice|--features|pitch"
    "screen.features_mode|--features|contour")
foreach(_c IN LISTS _cases)
    string(REPLACE "|" ";" _parts "${_c}")
    list(GET _parts 0 _code)
    list(SUBLIST _parts 1 -1 _args)
    screen(_out rc ${_args})
    string(JSON _ecode ERROR_VARIABLE _e GET "${_out}" error code)
    string(JSON _emsg ERROR_VARIABLE _e GET "${_out}" error message)
    string(FIND "${_emsg}" "[${_code}]" _at)
    if(NOT rc EQUAL 5 OR NOT _ecode STREQUAL "studio.validation.source" OR _at EQUAL -1 OR _out MATCHES "near_literal_ngram")
        fail("[${_c}]: exit ${rc}, code '${_ecode}', message '${_emsg}'")
    endif()
endforeach()

# An empty --tracks value: passed quoted, since a CMake list drops empty elements.
execute_process(COMMAND "${WS}" studio screen --references "${FIXTURES}/refs.json" --score "${FIXTURES}/copy-song.mgl"
                        --clock 2026-01-01T00:00:00Z --seed 1 --mode all_voice --tracks "" --json
                WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE rc)
string(JSON _ecode ERROR_VARIABLE _e GET "${_out}" error code)
string(JSON _emsg ERROR_VARIABLE _e GET "${_out}" error message)
string(FIND "${_emsg}" "[screen.tracks]" _at)
if(NOT rc EQUAL 5 OR NOT _ecode STREQUAL "studio.validation.source" OR _at EQUAL -1)
    fail("--tracks \"\": exit ${rc}, code '${_ecode}', message '${_emsg}'")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "mg2304_screen: ${_failures} failure(s)")
endif()
message(STATUS "mg2304_screen: OK")
