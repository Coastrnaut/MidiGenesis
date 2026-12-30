# Commands whose large suites run outside the gate, each once through both studio hosts on made-up input: one answer with its
# numbers and its refusals. MG-1647 melody expectancy, MG-1648 melody motifs, MG-1649 song dead-sections, MG-1129 stats
# proportion with newcombe_method 10, MG-918 plan set, MG-925 theory fixtures generate --version 2.
#   cmake -DWS=<midigenesis_ws> -DCORE=<midigenesis_studio_core> -DREPO=<repo> -DWORK=<dir> -P studio_small_commands.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${_hn}: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
# run(<expected exit> <expected error code or ""> args...): sets _o to the envelope.
macro(run want code)
    execute_process(COMMAND "${_h}" studio ${ARGN} --json OUTPUT_VARIABLE _o ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(JSON _code ERROR_VARIABLE _e GET "${_o}" error code)
    if(NOT _rc EQUAL ${want} OR (NOT "${code}" STREQUAL "" AND NOT _code STREQUAL "${code}"))
        fail("${ARGN}: exit ${_rc} ${_code}, want ${want} ${code}: ${_err}")
    endif()
endmacro()
# want(<value> <path in result...>)
macro(want value)
    string(JSON _v ERROR_VARIABLE _e GET "${_o}" result ${ARGN})
    if(NOT "${_v}" STREQUAL "${value}")
        fail("${ARGN} is '${_v}', want '${value}' ${_e}")
    endif()
endmacro()

# Bars 1-2 and 5-6 hold a four-note figure, bars 3-4 hold nothing.
file(WRITE "${WORK}/song.mgl" "MGL 1
COMPOSITION \"Made up gap\"
KEY C_MAJOR
TEMPO 110
SECTION A 2 BARS
SECTION GAP 2 BARS
SECTION B 2 BARS
HARMONY main { C | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK; SECTIONS A, B }
")
file(READ "${REPO}/tests/fixtures/r7/plan/expected/oracle.json" _oracle)
string(JSON _row GET "${_oracle}" plan_set 0)
foreach(_f file param value sha256)
    string(JSON _set_${_f} GET "${_row}" ${_f})
endforeach()
file(READ "${REPO}/tests/r6/theory/fixtures-v2/manifest.json" _manifest)
string(JSON _v2_set GET "${_manifest}" set_sha256)

foreach(_h "${CORE}" "${WS}")
    get_filename_component(_hn "${_h}" NAME_WE)
    file(MAKE_DIRECTORY "${WORK}/${_hn}")

    # MG-1647: the inputs of the second note are the two pitches before it, and nothing else is accepted as an input.
    run(0 "" melody expectancy --input "${WORK}/song.mgl")
    want("mg.studio.melody_expectancy/1" schema)
    want("explained" outcome)
    want("pitch" model_inputs 2)
    string(JSON _p ERROR_VARIABLE _e GET "${_o}" result notes 0 inputs pitch)
    string(JSON _q ERROR_VARIABLE _e2 GET "${_o}" result notes 0 inputs previous_pitch)
    if(_e OR _e2)
        fail("the first scored note has no pitch inputs: ${_o}")
    else()
        math(EXPR _step "${_p} - ${_q}")
        if(NOT _step EQUAL 4)
            fail("the first scored note is a step of ${_step}, want 4 (C to E)")
        endif()
    endif()
    run(2 "studio.usage.params" melody expectancy --input "${WORK}/song.mgl" --params "{\"velocity_weight\":1}")
    run(2 "studio.usage.track" melody expectancy --input "${WORK}/song.mgl" --track 9)

    # MG-1648: the figure is found on the notes; a part that is not there and an unknown parameter are refused.
    run(0 "" melody motifs --input "${WORK}/song.mgl")
    want("mg.studio.melody_motifs/1" schema)
    want("found" outcome)
    run(2 "studio.usage.track" melody motifs --input "${WORK}/song.mgl" --track 9)
    run(2 "studio.usage.track" melody motifs --input "${WORK}/song.mgl" --track lead)
    run(2 "studio.usage.params" melody motifs --input "${WORK}/song.mgl" --params "{\"min_notes\":2}")

    # MG-1649: the two silent bars are one finding.
    run(0 "" song dead-sections --input "${WORK}/song.mgl")
    want("dead_sections" outcome)
    want("6" bars_examined)
    string(JSON _n ERROR_VARIABLE _e LENGTH "${_o}" result findings)
    if(NOT _n EQUAL 1)
        fail("${_n} dead sections, want 1: ${_o}")
    endif()
    want("song.dead_section" findings 0 code)
    want("3" findings 0 first_bar)
    want("2" findings 0 bars)
    run(2 "studio.usage.params" song dead-sections --input "${WORK}/song.mgl" --params "{\"min_bars\":2}")

    # MG-1129 FR-002: 12, 9, 2, 21 pairs. Method 10 gives (0.0112425, 0.2953718), method 8 (0.0182102, 0.2891567); worked out
    # apart from the program from the Wilson limits of 21/44 and 14/44.
    foreach(_case "10;0.01124250;0.29537178" "8;0.01821022;0.28915665")
        list(GET _case 0 _m)
        run(0 "" stats proportion --params "{\"a\":12,\"b\":9,\"c\":2,\"d\":21,\"newcombe_method\":${_m}}")
        foreach(_i 0 1)
            math(EXPR _k "${_i} + 1")
            list(GET _case ${_k} _w)
            string(JSON _v ERROR_VARIABLE _e GET "${_o}" result risk_difference interval ${_i})
            string(FIND "${_v}" "${_w}" _at)
            if(NOT _at EQUAL 0)
                fail("method ${_m}, limit ${_i} is '${_v}', want ${_w}... ${_e}")
            endif()
        endforeach()
    endforeach()
    run(2 "" stats proportion --params "{\"a\":12,\"b\":9,\"c\":2,\"d\":21,\"newcombe_method\":9}")
    run(2 "" stats proportion --params "{\"k\":1,\"n\":4,\"newcombe_method\":10}")

    # MG-918 FR-006: one row of the pinned table, then the refusals; nothing is written over.
    run(0 "" plan set --input "${REPO}/${_set_file}" --param ${_set_param} --value ${_set_value} --probe --out "${WORK}/${_hn}/set.mgl")
    want("${_set_sha256}" sha256)
    run(7 "" plan set --input "${REPO}/${_set_file}" --param ${_set_param} --value ${_set_value} --out "${WORK}/${_hn}/set.mgl")
    run(2 "" plan set --input "${REPO}/${_set_file}" --param loudness --value 0.5 --out "${WORK}/${_hn}/no.mgl")
    run(2 "" plan set --input "${REPO}/${_set_file}" --param energy --value 1.5 --out "${WORK}/${_hn}/no.mgl")
    run(3 "" plan set --input "${WORK}/missing.mgl" --param energy --value 0.5 --out "${WORK}/${_hn}/no.mgl")
    if(EXISTS "${WORK}/${_hn}/no.mgl")
        fail("a refused plan set wrote a file")
    endif()

    # MG-925: the version 2 set equals the committed one, and its refusals.
    run(0 "" theory fixtures generate --version 2 --split dev --root "${REPO}" --out "${WORK}/${_hn}")
    want("mg.studio.theory_fixtures_generate/1" schema)
    want("2" version)
    want("${_v2_set}" set_sha256)
    run(2 "studio.usage.params" theory fixtures generate --version 3 --split dev --out "${WORK}/${_hn}")
    run(2 "studio.usage.params" theory fixtures generate --version 2 --split dev --root "${REPO}" --out "${WORK}/${_hn}" --definitions none.md)
    run(3 "studio.io.inputs" theory fixtures generate --version 2 --split dev --root "${WORK}" --out "${WORK}/${_hn}")
endforeach()
if(_failures GREATER 0)
    message(FATAL_ERROR "studio_small_commands: ${_failures} failure(s)")
endif()
message("studio_small_commands: OK")
