# MG-1536 cli.shape_expression: `midigenesis shape` shapes one track of an existing project with an ex_* strategy and,
# opt-in, writes its tempo map, sustain pedal and expression controller. Exit code decides (FATAL_ERROR on failure).
# Written, not run (owner direction 2026-12-12). Fixture: tests/fixtures/musicxml/tempo_key_changes.mgproj (track lead).
#   1. shape --strategy ex_accent_shaping writes a project; the lead track keeps every pitch in order and its count;
#   2. the same command twice gives byte-identical output (seeded);
#   3. --tempo-map --pedal --expression with ex_cadence_ritardando adds tempo changes and CC64/CC11 events, and the
#      printed summary says so; without them the summary reports 0 tempo changes and 0 controls;
#   4. an unknown track exits 5, a non-ex strategy exits 5, the input file is unchanged;
#   5. --out naming the input, also by another spelling, exits 2 and leaves the input as it was (MG-1387).
#   cmake -DEXE=<midigenesis> -DSRC=<fixture.mgproj> -DWORK=<scratch dir> -P shape_expression.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v EXE SRC WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "shape_expression: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(SHA256 "${SRC}" _src_hash)
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

# Pitches of the track called NAME in project PATH, as a list (order kept).
function(track_pitches out path name)
    file(READ "${path}" _all)
    string(FIND "${_all}" "\n" _nl)
    math(EXPR _nl "${_nl} + 1")
    string(SUBSTRING "${_all}" ${_nl} -1 _body)
    string(JSON _n LENGTH "${_body}" tracks)
    set(_p "")
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _tn GET "${_body}" tracks ${_i} name)
        if(_tn STREQUAL name)
            string(JSON _k LENGTH "${_body}" tracks ${_i} notes)
            math(EXPR _kl "${_k} - 1")
            foreach(_j RANGE ${_kl})
                string(JSON _pitch GET "${_body}" tracks ${_i} notes ${_j} pitch)
                list(APPEND _p "${_pitch}")
            endforeach()
        endif()
    endforeach()
    set(${out} "${_p}" PARENT_SCOPE)
endfunction()

execute_process(COMMAND "${EXE}" shape "${SRC}" --track lead --strategy ex_accent_shaping --seed 3 --out "${WORK}/a.mgproj"
                OUTPUT_VARIABLE _o1 ERROR_QUIET RESULT_VARIABLE _r1)
execute_process(COMMAND "${EXE}" shape "${SRC}" --track lead --strategy ex_accent_shaping --seed 3 --out "${WORK}/b.mgproj"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r2)
if(NOT _r1 EQUAL 0 OR NOT _r2 EQUAL 0)
    fail("1: shape exits ${_r1}/${_r2} (want 0)")
else()
    track_pitches(_before "${SRC}" lead)
    track_pitches(_after "${WORK}/a.mgproj" lead)
    if(NOT _before STREQUAL _after OR _before STREQUAL "")
        fail("1: the lead pitches changed (${_before} -> ${_after})")
    endif()
    file(SHA256 "${WORK}/a.mgproj" _ha)
    file(SHA256 "${WORK}/b.mgproj" _hb)
    if(NOT _ha STREQUAL _hb)
        fail("2: two seeded runs differ")
    endif()
    if(NOT _o1 MATCHES "pitches_unchanged=true tempo_changes=0 controls=0")
        fail("3: plain shape reports tempo changes or controls: ${_o1}")
    endif()
endif()

execute_process(COMMAND "${EXE}" shape "${SRC}" --track lead --strategy ex_cadence_ritardando --tempo-map --pedal --expression
                        --out "${WORK}/c.mgproj" OUTPUT_VARIABLE _o3 ERROR_QUIET RESULT_VARIABLE _r3)
if(NOT _r3 EQUAL 0)
    fail("3: shape with controls exits ${_r3}")
elseif(NOT _o3 MATCHES "tempo_changes=[1-9][0-9]* controls=[1-9]")
    fail("3: no tempo changes or controls reported: ${_o3}")
else()
    track_pitches(_before "${SRC}" lead)
    track_pitches(_after "${WORK}/c.mgproj" lead)
    if(NOT _before STREQUAL _after)
        fail("3: the lead pitches changed with controls")
    endif()
endif()

execute_process(COMMAND "${EXE}" shape "${SRC}" --track no_such_track --strategy ex_accent_shaping --out "${WORK}/d.mgproj"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r4)
execute_process(COMMAND "${EXE}" shape "${SRC}" --track lead --strategy contour_arch --out "${WORK}/e.mgproj"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r5)
if(NOT _r4 EQUAL 5 OR EXISTS "${WORK}/d.mgproj")
    fail("4: unknown track exits ${_r4} (want 5, no file)")
endif()
if(NOT _r5 EQUAL 5 OR EXISTS "${WORK}/e.mgproj")
    fail("4: a non-ex strategy exits ${_r5} (want 5, no file)")
endif()
file(SHA256 "${SRC}" _src_after)
if(NOT _src_hash STREQUAL _src_after)
    fail("4: the input project changed")
endif()

# Lead 2026-12-12 (second read): a second run on an already shaped song is refused when it would stack controls (the
# first run wrote a tempo map, pedal and CC11 into c.mgproj); nothing is written. Two runs without controls are allowed.
execute_process(COMMAND "${EXE}" shape "${WORK}/c.mgproj" --track lead --strategy ex_cadence_ritardando --tempo-map
                        --out "${WORK}/f.mgproj" OUTPUT_QUIET ERROR_VARIABLE _e6 RESULT_VARIABLE _r6)
if(NOT _r6 EQUAL 5 OR EXISTS "${WORK}/f.mgproj" OR NOT _e6 MATCHES "shape\\.already_shaped")
    fail("a second run with controls: exit ${_r6} (want 5, shape.already_shaped, no file): ${_e6}")
endif()
execute_process(COMMAND "${EXE}" shape "${WORK}/c.mgproj" --track lead --strategy ex_accent_shaping
                        --out "${WORK}/g.mgproj" OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r7)
if(NOT _r7 EQUAL 5)
    fail("a run after one with controls: exit ${_r7} (want 5)")
endif()
execute_process(COMMAND "${EXE}" shape "${WORK}/a.mgproj" --track lead --strategy ex_phrase_crescendo
                        --out "${WORK}/h.mgproj" OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r8)
if(NOT _r8 EQUAL 0)
    fail("two runs without controls: exit ${_r8} (want 0)")
endif()

# 5. On a copy, so that a fault cannot change the fixture.
file(COPY_FILE "${SRC}" "${WORK}/own.mgproj")
foreach(_out own.mgproj ./own.mgproj)
    execute_process(COMMAND "${EXE}" shape own.mgproj --track lead --strategy ex_accent_shaping --out "${_out}" WORKING_DIRECTORY "${WORK}"
                    OUTPUT_QUIET ERROR_VARIABLE _e9 RESULT_VARIABLE _r9)
    file(SHA256 "${WORK}/own.mgproj" _own)
    if(NOT _r9 EQUAL 2 OR NOT _e9 MATCHES "--out names the input file" OR NOT _own STREQUAL _src_hash)
        fail("5: --out ${_out} names the input: exit ${_r9} (want 2, input unchanged): ${_e9}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "shape_expression: ${_failures} failure(s)")
endif()
message("shape_expression: OK")
