# MG-4274 cli.auto_engine_swaps: best of n names the engine that played (midigenesis_ws, offline).
# The bass of the planted plan has seven semitones and bass_walking needs an octave, so another engine writes it in every version.
# Every version, the winner and the status of the run say so; with a register of two octaves the number is 0. Another kind of run looks for
# no swap and gives no number. Of two more songs one has a swap in section B only: both keep the revision of the program before MG-4274.
# Inputs: -DWS= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(expect value want what)
    if(NOT "${value}" STREQUAL "${want}")
        message(STATUS "FAIL: ${what}: got '${value}' want '${want}'")
        math(EXPR _failures "${_failures} + 1")
    endif()
endmacro()
# Song revisions of the seeds 1 and 2, made with the build of 9ad061f557.
set(_one_section r1-3b32b7f5a940f10aa4365b83fb242f308ff0f100a988000c59a3a418a51ebe3c r1-4ecf7c5db8c165d06c6e0b0066d86a49fe73c5f309689588c5c6aeb7011533b2)
set(_no_section r1-9cd04806eb08ccefaa17986bfdeab431bd387a29e35835cfd42d9b54d58e1664 r1-e75ffebd28f2b8bc7288ebd3449b00bc04cf7a1759c19e2a095a8de236a81a08)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(ws out)
    execute_process(COMMAND "${WS}" ${ARGN} OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "exit ${_rc}: ${ARGN}\n${_o}\n${_e}")
    endif()
    set(${out} "${_o}" PARENT_SCOPE)
endfunction()

# Runs an arm (3 versions for best of n) on a plan with this bass; the answer goes to `run`, the status to `status`.
macro(run_arm name arm title engine register bars_a bars_b)
    file(WRITE "${WORK}/${name}.mgl" "MGL 1
COMPOSITION \"${title}\"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION A ${bars_a} BARS
SECTION B ${bars_b} BARS
HARMONY main { [I | vi | IV | V] }
TRACK BASS { ENGINE ${engine}; ROLE bass; REGISTER ${register} }
TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }
")
    ws(_ import "${WORK}/${name}.mgl" --into "${WORK}/${name}" --json)
    ws(run studio auto run --project "${WORK}/${name}" --provider offline --plan "${WORK}/${name}.mgl" --arm ${arm} --n 3
        --stop "{\"max_iterations\":2}" --seed 1 --clock 2026-01-01T00:00:00Z --json)
    ws(status studio auto status --project "${WORK}/${name}" --run 1 --json)
endmacro()

run_arm(narrow best-of-n "Narrow" bass_walking C2..G2 4 4)
foreach(_i RANGE 2)
    string(JSON _n ERROR_VARIABLE _e GET "${run}" result candidates ${_i} engine_swap_count)
    expect("${_n}" 2 "version ${_i}: number")
    string(JSON _n ERROR_VARIABLE _e LENGTH "${run}" result candidates ${_i} engine_swaps)
    expect("${_n}" 2 "version ${_i}: swaps")
endforeach()
foreach(_answer run status)
    string(JSON _n ERROR_VARIABLE _e GET "${${_answer}}" result engine_swap_count)
    expect("${_n}" 2 "${_answer}: number of the winner")
    string(JSON _n ERROR_VARIABLE _e LENGTH "${${_answer}}" result engine_swaps)
    expect("${_n}" 2 "${_answer}: swaps of the winner")
    string(JSON _v ERROR_VARIABLE _e GET "${${_answer}}" result engine_swaps 1 asked)
    expect("${_v}" bass_walking "${_answer}: asked")
    string(JSON _v ERROR_VARIABLE _e GET "${${_answer}}" result engine_swaps 1 played)
    expect("${_v}" tresillo_bass "${_answer}: played")
    string(JSON _v ERROR_VARIABLE _e GET "${${_answer}}" result engine_swaps 1 section)
    expect("${_v}" B "${_answer}: section")
endforeach()

run_arm(wide best-of-n "Narrow" bass_walking C2..C4 4 4)
foreach(_answer run status)
    if("${${_answer}}" MATCHES "engine_swaps")
        expect("a swap is named" "none" "wide ${_answer}")
    endif()
    string(JSON _n ERROR_VARIABLE _e GET "${${_answer}}" result engine_swap_count)
    expect("${_n}" 0 "wide ${_answer}: number")
endforeach()
string(JSON _n ERROR_VARIABLE _e GET "${run}" result candidates 2 engine_swap_count)
expect("${_n}" 0 "wide version 2: number")

run_arm(other single "Narrow" bass_walking C2..G2 4 4)
foreach(_answer run status)
    string(JSON _n ERROR_VARIABLE _e GET "${${_answer}}" result engine_swap_count)
    if("${_n}" STREQUAL "0")
        expect("0 swaps" "no number" "single ${_answer}: nobody looked")
    endif()
endforeach()

# af_ground_bass needs five bars: with two bars in section B another engine writes it there, and only there.
run_arm(one best-of-n "One section" af_ground_bass C2..C4 8 2)
foreach(_i RANGE 1)
    string(JSON _r ERROR_VARIABLE _e GET "${run}" result candidates ${_i} revision)
    list(GET _one_section ${_i} _want)
    expect("${_r}" "${_want}" "one section, version ${_i}: the song of before")
    foreach(_field_want "track=BASS" "section=B" "asked=af_ground_bass" "played=bass_root_fifth")
        string(REGEX MATCH "^([a-z]+)=(.+)$" _ "${_field_want}")
        set(_field "${CMAKE_MATCH_1}")
        set(_value "${CMAKE_MATCH_2}")
        string(JSON _v ERROR_VARIABLE _e GET "${run}" result candidates ${_i} engine_swaps 0 ${_field})
        expect("${_v}" "${_value}" "one section, version ${_i}: ${_field}")
    endforeach()
    string(JSON _n ERROR_VARIABLE _e GET "${run}" result candidates ${_i} engine_swap_count)
    expect("${_n}" 1 "one section, version ${_i}: number")
endforeach()
run_arm(none best-of-n "One section" af_ground_bass C2..C4 8 8)
foreach(_i RANGE 1)
    string(JSON _r ERROR_VARIABLE _e GET "${run}" result candidates ${_i} revision)
    list(GET _no_section ${_i} _want)
    expect("${_r}" "${_want}" "no section, version ${_i}: the song of before")
    string(JSON _n ERROR_VARIABLE _e GET "${run}" result candidates ${_i} engine_swap_count)
    expect("${_n}" 0 "no section, version ${_i}: number")
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "auto_engine_swaps: ${_failures} failure(s)")
endif()
message(STATUS "auto_engine_swaps: OK")
