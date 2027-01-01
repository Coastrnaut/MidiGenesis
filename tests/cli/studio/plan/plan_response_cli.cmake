# MG-3331 cli.studio_plan_response: `studio plan response` through the real programs, on plans made here
# (contract specs/3331-mg-3331-full-review-group-draft-05a/contracts/plan-response.md).
#   cmake -DWS=<midigenesis_ws> -DCORE=<midigenesis_studio_core> -DWORK=<dir> -P plan_response_cli.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v WS CORE WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "plan_response_cli: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
# response(<exe> <arguments>...): sets _rc and _o.
macro(response exe)
    execute_process(COMMAND "${exe}" studio plan response --mgl "${WORK}/song.mgl" ${ARGN} --json
                    OUTPUT_VARIABLE _o ERROR_VARIABLE _err RESULT_VARIABLE _rc)
endmacro()
function(get out)
    string(JSON _v ERROR_VARIABLE _e GET "${_o}" result ${ARGN})
    if(_e)
        set(_v "<missing>")
    endif()
    set(${out} "${_v}" PARENT_SCOPE)
endfunction()

file(WRITE "${WORK}/song.mgl" "MGL 1
KEY D_MINOR
TEMPO 120
SECTION VERSE 4 BARS { ENERGY 0.3 }
SECTION CHORUS 4 BARS { ENERGY 0.6 }
HARMONY { i | VI | III | VII }
TRACK DRUMS { ENGINE drums_rock; ROLE drums; IN CHORUS { PARAM energy = 0.5 } }
TRACK PAD { ENGINE pad_voice_led; ROLE pad }
")
file(GLOB _before RELATIVE "${WORK}" "${WORK}/*")
foreach(_exe "${WS}" "${CORE}")
    get_filename_component(_host "${_exe}" NAME_WE)
    response("${_exe}" --param energy --from 0 --to 1 --seed 7)
    get(_drums tracks 0 result)
    get(_cause tracks 0 causes 0 cause)
    get(_held tracks 0 causes 0 value)
    get(_pad tracks 1 result)
    get(_added tracks 1 inside added)
    get(_louder tracks 1 inside velocity_changed)
    get(_bars tracks 1 bars 7 bar)
    if(NOT _rc EQUAL 0 OR NOT "${_drums} ${_cause} ${_held}" STREQUAL "changed overridden 0.5" OR NOT "${_pad} ${_added} ${_bars}" STREQUAL "changed 0 8"
       OR NOT _louder GREATER 0)
        fail("${_host} energy: exit ${_rc}, drums ${_drums} ${_cause} ${_held}, pad ${_pad}, ${_added} added, ${_louder} with another velocity: ${_o}")
    endif()
    set(_first "${_o}")
    response("${_exe}" --param energy --from 0 --to 1 --seed 7)
    if(NOT _o STREQUAL _first)
        fail("${_host}: a second run gives other bytes")
    endif()

    # The person's view names the change and, apart from it, the value of the plan that holds instead.
    execute_process(COMMAND "${_exe}" studio plan response --mgl "${WORK}/song.mgl" --param energy --from 0 --to 1 --seed 7
                    OUTPUT_VARIABLE _text ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0 OR NOT _text MATCHES "PAD: changed, 0 notes added" OR NOT _text MATCHES "energy 0\\.5 for this section, which holds instead \\(CHORUS\\)")
        fail("${_host} text: exit ${_rc}: ${_text}")
    endif()

    # The drum engine takes velocity up to 1.5: with 2 there is no song, which is an answer and not an error of the command.
    response("${_exe}" --param velocity --from 1 --to 2)
    get(_status status)
    get(_failed failed_value)
    if(NOT _rc EQUAL 0 OR NOT _status STREQUAL "unavailable" OR NOT _failed EQUAL 2)
        fail("${_host} unavailable: exit ${_rc}, ${_status}, failed value ${_failed}: ${_o}")
    endif()

    foreach(_case "value;--param;density;--from;0.5;--to;1.4" "value;--param;density;--from;0.5;--to;much" "same_value;--param;energy;--from;0.5;--to;0.5"
                  "param;--param;loudness;--from;0;--to;1" "no_line;--param;swing;--from;0;--to;1" "section;--param;energy;--from;0;--to;1;--section;BRIDGE")
        list(POP_FRONT _case _code)
        response("${_exe}" ${_case})
        if(NOT _rc EQUAL 2 OR NOT _o MATCHES "studio\\.usage\\.${_code}\"")
            fail("${_host} ${_case}: exit ${_rc}, want 2 and studio.usage.${_code}: ${_o}")
        endif()
    endforeach()
endforeach()
file(GLOB _after RELATIVE "${WORK}" "${WORK}/*")
if(NOT "${_after}" STREQUAL "${_before}")
    fail("the command wrote files: ${_after}")
endif()

# A stored song keeps its newest version (SC-003). The core program has no stored songs.
execute_process(COMMAND "${WS}" import "${WORK}/song.mgl" --into "${WORK}/project" --json OUTPUT_VARIABLE _o ERROR_VARIABLE _err RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    fail("import: exit ${_rc}: ${_o}${_err}")
endif()
macro(head out)
    execute_process(COMMAND "${WS}" studio info --project "${WORK}/project" --json OUTPUT_VARIABLE _o ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    get(${out} head revision)
endmacro()
head(_old)
response("${WS}" --param energy --from 0 --to 1 --project "${WORK}/project")
get(_drums tracks 0 result)
if(NOT _rc EQUAL 0 OR NOT _drums STREQUAL "changed")
    fail("over a stored song: exit ${_rc}, drums ${_drums}: ${_o}${_err}")
endif()
head(_new)
if(_old STREQUAL "<missing>" OR NOT _old STREQUAL _new)
    fail("the stored song's newest version was ${_old} and is ${_new}")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "plan_response_cli: ${_failures} failure(s)")
endif()
message(STATUS "studio_plan_response: OK")
