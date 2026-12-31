# MG-2376 cli.mg2376_open_end: `studio analyze form-review --open-end SECTION` through the real executable (cmake -P, offline).
#  - the prechorus closes on the tonic (I); the answer has open_end with a changed plan whose harmony for the prechorus ends on
#    V, and the text says that nothing was stored; the changed plan opens as a song, and there the prechorus is open already;
#  - without the option the answer has no open_end and the review is the same; the input file is unchanged;
#  - refused with the form specialist's codes and no review printed: a section that ends open already, the last section, an
#    unknown section (exit 5) and a section whose last chord is locked (exit 7).
# Inputs: -DWS= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(review song out_var rc_var)
    execute_process(COMMAND "${WS}" studio analyze form-review --input "${song}" --seed 1 --clock 2026-01-01T00:00:00Z ${ARGN}
                    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_plan [=[MGL 1
COMPOSITION "Open prechorus"
PPQ 96
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION verse 4 BARS { ENERGY 0.5; HARMONY vp }
SECTION prechorus 4 BARS { ENERGY 0.6; HARMONY vp }
SECTION chorus 4 BARS { ENERGY 0.8; HARMONY ch }
HARMONY vp { I | vi | IV | I }
HARMONY ch { IV | V | vi | I }
TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }
TRACK BASS { ENGINE bass_octave; ROLE bass; REGISTER E1..E3 }
]=])
file(WRITE "${WORK}/song.mgl" "${_plan}")
string(REPLACE "IV | I }" "IV | I; LOCK BAR 4 }" _locked "${_plan}")
file(WRITE "${WORK}/locked.mgl" "${_locked}")
file(SHA256 "${WORK}/song.mgl" _before)

review("${WORK}/song.mgl" _plain _rc --json)
string(JSON _none ERROR_VARIABLE _missing GET "${_plain}" result open_end)
if(NOT _rc EQUAL 0 OR NOT _missing)
    fail("without the option: exit ${_rc}, open_end '${_none}'")
endif()
review("${WORK}/song.mgl" _open _rc --open-end prechorus --json)
string(JSON _changed ERROR_VARIABLE _e GET "${_open}" result open_end plan_mgl)
string(JSON _confirmed ERROR_VARIABLE _e2 GET "${_open}" result open_end confirmed)
if(NOT _rc EQUAL 0 OR _e OR NOT _confirmed)
    fail("--open-end prechorus: exit ${_rc}, confirmed '${_confirmed}' ${_e}: ${_open}")
elseif(NOT _changed MATCHES "HARMONY vp_open_prechorus {[^}]*[| ]V[ ;}]")
    fail("the changed plan has no harmony of its own for the prechorus: ${_changed}")
else()
    file(WRITE "${WORK}/changed.mgl" "${_changed}")
    review("${WORK}/changed.mgl" _again _rc --open-end prechorus --json)
    string(JSON _code ERROR_VARIABLE _e GET "${_again}" error code)
    if(NOT _rc EQUAL 5 OR NOT _code STREQUAL "orch.form.bad_request")
        fail("the changed plan should open as a song whose prechorus is open already: exit ${_rc}: ${_again}")
    endif()
endif()
string(JSON _a ERROR_VARIABLE _e GET "${_plain}" result review)
string(JSON _b ERROR_VARIABLE _e GET "${_open}" result review)
if(NOT _a STREQUAL _b)
    fail("the option changed the review")
endif()
review("${WORK}/song.mgl" _text _rc --open-end prechorus)
if(NOT _rc EQUAL 0 OR NOT _text MATCHES "open end of prechorus: its last bar plays V, a half cadence. Nothing was stored")
    fail("the text form: exit ${_rc}: ${_text}")
endif()

foreach(_case "song;chorus;5;orch.form.bad_request" "song;bridge;5;orch.form.bad_request" "locked;prechorus;7;orch.form.locked")
    list(GET _case 0 _song)
    list(GET _case 1 _section)
    list(GET _case 2 _exit)
    list(GET _case 3 _want)
    review("${WORK}/${_song}.mgl" _r _rc --open-end ${_section} --json)
    string(JSON _code ERROR_VARIABLE _e GET "${_r}" error code)
    string(JSON _review ERROR_VARIABLE _absent GET "${_r}" result review)
    if(NOT _rc EQUAL _exit OR NOT _code STREQUAL _want OR NOT _absent)
        fail("${_song}, ${_section}: exit ${_rc} and code '${_code}', expected ${_exit} and ${_want}: ${_r}")
    endif()
endforeach()

file(SHA256 "${WORK}/song.mgl" _after)
if(NOT _before STREQUAL _after)
    fail("the input file changed")
endif()
if(_failures GREATER 0)
    message(FATAL_ERROR "mg2376_open_end_cli: ${_failures} failure(s)")
endif()
message(STATUS "mg2376_open_end_cli: OK")
