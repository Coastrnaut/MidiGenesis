# MG-4274 cli.auto_engine_swaps: best of n names the engine that played (midigenesis_ws, offline).
# The bass of the planted plan has seven semitones and bass_walking needs an octave, so another engine writes it in every version.
# Every version, the winner and the status of the run say so; with a register of two octaves nothing is said.
# Inputs: -DWS= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(expect value want what)
    if(NOT "${value}" STREQUAL "${want}")
        message(STATUS "FAIL: ${what}: got '${value}' want '${want}'")
        math(EXPR _failures "${_failures} + 1")
    endif()
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(ws out)
    execute_process(COMMAND "${WS}" ${ARGN} OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "exit ${_rc}: ${ARGN}\n${_o}\n${_e}")
    endif()
    set(${out} "${_o}" PARENT_SCOPE)
endfunction()

# Runs best of three on a plan with this bass register; the answer goes to `run`, the status to `status`.
macro(best_of_three name register)
    file(WRITE "${WORK}/${name}.mgl" "MGL 1
COMPOSITION \"Narrow\"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { [I | vi | IV | V] }
TRACK BASS { ENGINE bass_walking; ROLE bass; REGISTER ${register} }
TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }
")
    ws(_ import "${WORK}/${name}.mgl" --into "${WORK}/${name}" --json)
    ws(run studio auto run --project "${WORK}/${name}" --provider offline --plan "${WORK}/${name}.mgl" --arm best-of-n --n 3
        --stop "{\"max_iterations\":2}" --seed 1 --clock 2026-01-01T00:00:00Z --json)
    ws(status studio auto status --project "${WORK}/${name}" --run 1 --json)
endmacro()

best_of_three(narrow C2..G2)
foreach(_i RANGE 2)
    string(JSON _n ERROR_VARIABLE _e LENGTH "${run}" result candidates ${_i} engine_swaps)
    expect("${_n}" 2 "version ${_i}: swaps")
endforeach()
foreach(_answer run status)
    string(JSON _n ERROR_VARIABLE _e LENGTH "${${_answer}}" result engine_swaps)
    expect("${_n}" 2 "${_answer}: swaps of the winner")
    string(JSON _v ERROR_VARIABLE _e GET "${${_answer}}" result engine_swaps 1 asked)
    expect("${_v}" bass_walking "${_answer}: asked")
    string(JSON _v ERROR_VARIABLE _e GET "${${_answer}}" result engine_swaps 1 played)
    expect("${_v}" tresillo_bass "${_answer}: played")
    string(JSON _v ERROR_VARIABLE _e GET "${${_answer}}" result engine_swaps 1 section)
    expect("${_v}" B "${_answer}: section")
endforeach()

best_of_three(wide C2..C4)
foreach(_answer run status)
    if("${${_answer}}" MATCHES "engine_swaps")
        expect("a swap is named" "none" "wide ${_answer}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "auto_engine_swaps: ${_failures} failure(s)")
endif()
message(STATUS "auto_engine_swaps: OK")
