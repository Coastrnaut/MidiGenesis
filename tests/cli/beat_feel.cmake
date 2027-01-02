# MG-3496 cli.beat_feel: `midigenesis beat-feel`, `midigenesis bass-lag` and `generate --kick-bass --bass-budget`.
#   1. beat-feel --delay-beats 1 --delay-ms 30 on the lead writes a project; the drums, bass and piano notes are unchanged
#      and the summary counts the delayed notes (AC-1);
#   2. --regions prints one line per region, done or not done (AC-5); --swing with --regions, a malformed number and an
#      unknown track are refused (exit 2, 2, 5);
#      2b: a delay on beat 2 together with --swing on straight eighths delays the beat-2 notes only and swings the off-beat
#      eighths only, no note both (US1 AC-2, AC-4);
#   3. bass-lag prints the matched notes and a constant lag line (AC-6);
#   4. generate --kick-bass --bass-budget 4 names the kicks the budget dropped (AC-2); --bass-budget alone exits 5;
#      --kick-bass with --drums-follow-bass exits 5; the help names --kick-bass [--bass-budget N].
# Written, not run (owner direction 2026-12-12). Fixture: tests/fixtures/musicxml/tempo_key_changes.mgproj.
#   cmake -DEXE=<midigenesis> -DSRC=<fixture.mgproj> -DWORK=<scratch dir> -P beat_feel.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v EXE SRC WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "beat_feel: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

# Starts and pitches of the track called NAME in project PATH, as a list "start:pitch" (order kept).
function(track_notes out path name)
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
                string(JSON _s GET "${_body}" tracks ${_i} notes ${_j} 1)  # notes are [id, start, duration, pitch, velocity, ...]
                string(JSON _pitch GET "${_body}" tracks ${_i} notes ${_j} 3)
                list(APPEND _p "${_s}:${_pitch}")
            endforeach()
        endif()
    endforeach()
    set(${out} "${_p}" PARENT_SCOPE)
endfunction()

# 1. downbeat delay on the lead only
execute_process(COMMAND "${EXE}" beat-feel "${SRC}" --track lead --delay-beats 1 --delay-ms 30 --out "${WORK}/delay.mgproj"
                OUTPUT_VARIABLE _o1 ERROR_VARIABLE _e1 RESULT_VARIABLE _r1)
if(NOT _r1 EQUAL 0)
    fail("1: beat-feel exits ${_r1}: ${_e1}")
else()
    if(NOT _o1 MATCHES "beat_feel track=lead delayed=[1-9]")
        fail("1: the summary names no delayed note: ${_o1}")
    endif()
    foreach(_t drums bass piano)
        track_notes(_b "${SRC}" ${_t})
        track_notes(_a "${WORK}/delay.mgproj" ${_t})
        if(NOT _b STREQUAL _a)
            fail("1: track ${_t} changed")
        endif()
    endforeach()
    track_notes(_lb "${SRC}" lead)
    track_notes(_la "${WORK}/delay.mgproj" lead)
    if(_lb STREQUAL _la)
        fail("1: the lead did not change")
    endif()
endif()

# 2. regions and refusals
execute_process(COMMAND "${EXE}" beat-feel "${SRC}" --track lead --regions 1-2:0.6,2-3:0.66 --out "${WORK}/regions.mgproj"
                OUTPUT_VARIABLE _o2 ERROR_VARIABLE _e2 RESULT_VARIABLE _r2)
if(NOT _r2 EQUAL 0 OR NOT _o2 MATCHES "region 1 bars 1-2 swing 0.6: (done|not done)" OR NOT _o2 MATCHES "region 2 bars 2-3 swing 0.66: (done|not done)")
    fail("2: regions exit ${_r2}: ${_o2}${_e2}")
endif()
execute_process(COMMAND "${EXE}" beat-feel "${SRC}" --track lead --swing 0.6 --regions 1-2:0.6 --out "${WORK}/x.mgproj"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r2a)
execute_process(COMMAND "${EXE}" beat-feel "${SRC}" --track lead --delay-beats 1 --delay-ms 2x --out "${WORK}/x.mgproj"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r2b)
execute_process(COMMAND "${EXE}" beat-feel "${SRC}" --track nobody --delay-beats 1 --delay-ms 30 --out "${WORK}/x.mgproj"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r2c)
if(NOT _r2a EQUAL 2 OR NOT _r2b EQUAL 2 OR NOT _r2c EQUAL 5)
    fail("2: refusals exit ${_r2a}/${_r2b}/${_r2c} (want 2/2/5)")
endif()

# 2b. delay and swing together: four bars of straight eighths (tick i * 240 at 480 ticks per quarter, 120 bpm)
file(WRITE "${WORK}/eighths.mgl" "MGL 1
COMPOSITION \"Eighths\"
KEY C_MAJOR
TEMPO 120
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME RUN { MOTIF C4 D4 E4 F4 G4 F4 E4 D4; RHYTHM 1/8 1/8 1/8 1/8 1/8 1/8 1/8 1/8 }
TRACK LEAD { ROLE LEAD; THEME RUN }
")
execute_process(COMMAND "${EXE}" mgl compile "${WORK}/eighths.mgl" --out "${WORK}/eighths.mid" OUTPUT_QUIET ERROR_VARIABLE _e2d RESULT_VARIABLE _r2d)
execute_process(COMMAND "${EXE}" beat-feel "${WORK}/eighths.mid" --track LEAD --delay-beats 2 --delay-ms 20 --swing 0.66 --out "${WORK}/both.mgproj"
                OUTPUT_VARIABLE _o2e ERROR_VARIABLE _e2e RESULT_VARIABLE _r2e)
if(NOT _r2d EQUAL 0 OR NOT _r2e EQUAL 0 OR NOT _o2e MATCHES "beat_feel track=[^ ]+ delayed=4 swung=16 unchanged=12 ")
    fail("2b: compile exit ${_r2d}, beat-feel exit ${_r2e}: ${_o2e}${_e2d}${_e2e}")
else()
    track_notes(_both "${WORK}/both.mgproj" LEAD)
    set(_got "")
    foreach(_note ${_both})
        string(REGEX REPLACE ":.*" "" _start "${_note}")
        list(APPEND _got ${_start})
    endforeach()
    set(_want "")
    foreach(_i RANGE 31)
        math(EXPR _tick "${_i} * 240")
        math(EXPR _half "${_i} % 2")
        math(EXPR _beat "${_i} % 8")
        if(_half EQUAL 1)
            math(EXPR _tick "${_tick} + 77")  # 0.66 of the beat instead of 0.5, and nothing of the delay
        elseif(_beat EQUAL 2)
            math(EXPR _tick "${_tick} + 19")  # 20 ms at 120 bpm
        endif()
        list(APPEND _want ${_tick})
    endforeach()
    if(NOT "${_got}" STREQUAL "${_want}")
        fail("2b: the starts are ${_got}, want ${_want}")
    endif()
endif()

# 2c. MG-4570: the first line counts what --regions moved
execute_process(COMMAND "${EXE}" beat-feel "${WORK}/eighths.mid" --track LEAD --regions 1-2:0.66 --out "${WORK}/counted.mgproj"
                OUTPUT_VARIABLE _o2f ERROR_VARIABLE _e2f RESULT_VARIABLE _r2f)
if(NOT _r2f EQUAL 0 OR NOT _o2f MATCHES " delayed=0 swung=8 unchanged=24 " OR NOT _o2f MATCHES "done \\(8 moved\\)")
    fail("2c: exit ${_r2f}: ${_o2f}${_e2f}")
endif()

# 3. bass lag
execute_process(COMMAND "${EXE}" bass-lag "${SRC}" --bass bass --drums drums OUTPUT_VARIABLE _o3 ERROR_VARIABLE _e3 RESULT_VARIABLE _r3)
if(NOT _r3 EQUAL 0 OR NOT _o3 MATCHES "bass_lag bass=bass drums=drums bass_notes=[0-9]+ matched=" OR NOT _o3 MATCHES "constant lag: ")
    fail("3: bass-lag exit ${_r3}: ${_o3}${_e3}")
endif()
# The words for a bass 24 ticks after the kick (eighth notes, kick on 1 and 3), one 24 ticks before it, and drums without a kick.
function(lag_line name kit bass want)
    file(WRITE "${WORK}/${name}.mgl" "MGL 1\nTEMPO 120\nSECTION A 2 BARS\nTRACK DRUMS { ROLE DRUMS }\nTRACK BASS { ROLE BASS }\n"
         "PATCH TRACK DRUMS BARS 1..1 { NOTE ${kit} AT BAR 1 LENGTH 1/8; NOTE ${kit} AT BAR 1 BEAT 3 LENGTH 1/8 }\n"
         "PATCH TRACK BASS BARS 1..1 { ${bass} }\n")
    execute_process(COMMAND "${EXE}" mgl compile "${WORK}/${name}.mgl" --out "${WORK}/${name}.mid" OUTPUT_QUIET ERROR_VARIABLE _e RESULT_VARIABLE _r)
    execute_process(COMMAND "${EXE}" bass-lag "${WORK}/${name}.mid" --bass BASS --drums DRUMS OUTPUT_VARIABLE _o ERROR_VARIABLE _e2 RESULT_VARIABLE _r2)
    string(FIND "${_o}" "\nconstant lag: ${want}\n" _at)
    if(NOT _r EQUAL 0 OR NOT _r2 EQUAL 0 OR _at EQUAL -1)
        fail("3: ${name}: exit ${_r}, ${_r2}; want 'constant lag: ${want}' in: ${_o}${_e}${_e2}")
        set(_failures ${_failures} PARENT_SCOPE)
    endif()
endfunction()
set(_late "")
foreach(_beat 21/20 31/20 41/20 51/20 61/20 71/20 81/20 91/20)
    list(APPEND _late "NOTE E1 AT BAR 1 BEAT ${_beat} LENGTH 1/16")
endforeach()
string(REPLACE ";" "; " _late "${_late}")
set(_early "NOTE E1 AT BAR 1 BEAT 2 LENGTH 1/16; NOTE E1 AT BAR 1 BEAT 59/20 LENGTH 1/16")
lag_line(late C2 "${_late}" "24 ticks (25.0 ms), 2 of 8 bass notes matched")
lag_line(early C2 "${_early}" "not measured, the bass plays before 1 kick")
lag_line(nokick D2 "${_late}" "not measured, the drums have no kick")

# 4. kick-bass budget (the drum part is the same with and without it)
foreach(_n 0 4)
    set(_budget "")
    if(_n GREATER 0)
        set(_budget --bass-budget ${_n})
    endif()
    execute_process(COMMAND "${EXE}" generate --preset pop --seed 4 --bars 16 --kick-bass ${_budget} --out "${WORK}/kd${_n}.mid" --project "${WORK}/kd${_n}.mgproj"
                    OUTPUT_QUIET ERROR_VARIABLE _e4k RESULT_VARIABLE _r4k)
    if(NOT _r4k EQUAL 0)
        fail("4: generate --kick-bass ${_budget} --project exit ${_r4k}: ${_e4k}")
    endif()
endforeach()
file(READ "${WORK}/kd0.mgproj" _all)
string(FIND "${_all}" "\n" _nl)
math(EXPR _nl "${_nl} + 1")
string(SUBSTRING "${_all}" ${_nl} -1 _all)
string(JSON _n LENGTH "${_all}" tracks)
math(EXPR _last "${_n} - 1")
set(_same 0)
set(_changed 0)
foreach(_i RANGE ${_last})
    string(JSON _name GET "${_all}" tracks ${_i} name)
    string(JSON _channel GET "${_all}" tracks ${_i} channel)
    track_notes(_a "${WORK}/kd0.mgproj" "${_name}")
    track_notes(_b "${WORK}/kd4.mgproj" "${_name}")
    if(NOT "${_a}" STREQUAL "${_b}")
        math(EXPR _changed "${_changed} + 1")
    endif()
    if(_channel EQUAL 9)
        math(EXPR _same "${_same} + 1")
        if("${_a}" STREQUAL "" OR NOT "${_a}" STREQUAL "${_b}")
            fail("4: the budget changed the drum part ${_name}")
        endif()
    endif()
endforeach()
if(_same EQUAL 0 OR _changed EQUAL 0)
    fail("4: found ${_same} drum parts and ${_changed} parts that the budget changed")
endif()
execute_process(COMMAND "${EXE}" generate --preset pop --seed 4 --bars 16 --kick-bass --bass-budget 4 --out "${WORK}/kb.mid"
                OUTPUT_VARIABLE _o4 ERROR_VARIABLE _e4 RESULT_VARIABLE _r4)
if(NOT _r4 EQUAL 0 OR NOT _o4 MATCHES "note: section [^\n]*: bass budget 4 dropped the bass note on the (accented )?kick at bar [0-9]+ beat [0-9]+")
    fail("4: generate --kick-bass --bass-budget 4 exit ${_r4}: ${_o4}${_e4}")
endif()
execute_process(COMMAND "${EXE}" generate --preset pop --seed 4 --bars 16 --bass-budget 4 --out "${WORK}/kb2.mid"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _r4b)
if(NOT _r4b EQUAL 5)
    fail("4: --bass-budget without --kick-bass exits ${_r4b} (want 5)")
endif()
# lead 2026-12-13 00:53: --kick-bass with --drums-follow-bass is refused; the help names --kick-bass and --bass-budget.
execute_process(COMMAND "${EXE}" generate --preset pop --seed 4 --bars 16 --kick-bass --drums-follow-bass --out "${WORK}/kb3.mid"
                OUTPUT_QUIET ERROR_VARIABLE _e4c RESULT_VARIABLE _r4c)
if(NOT _r4c EQUAL 5 OR NOT _e4c MATCHES "cannot be combined")
    fail("4: --kick-bass with --drums-follow-bass exits ${_r4c} (want 5): ${_e4c}")
endif()
# MG-2073: --drums-follow-parts prints its notes, is stored in the project, and is refused with --kick-bass.
execute_process(COMMAND "${EXE}" generate --preset pop --seed 4 --bars 16 --drums-follow-parts --out "${WORK}/fp.mid" --project "${WORK}/fp.mgproj"
                OUTPUT_VARIABLE _o4d ERROR_VARIABLE _e4d RESULT_VARIABLE _r4d)
if(NOT _r4d EQUAL 0 OR NOT _o4d MATCHES "note: section [^\n]* (kicks follow the bass|fill fits the parts) \\(")
    fail("4: --drums-follow-parts exit ${_r4d}: ${_o4d}${_e4d}")
else()
    file(READ "${WORK}/fp.mgproj" _p4d)
    string(FIND "${_p4d}" "drumsFollowParts" _at4d)
    if(_at4d EQUAL -1)
        fail("4: the --drums-follow-parts project does not store the switch")
    endif()
endif()
execute_process(COMMAND "${EXE}" generate --preset pop --seed 4 --bars 16 --kick-bass --drums-follow-parts --out "${WORK}/kb4.mid"
                OUTPUT_QUIET ERROR_VARIABLE _e4f RESULT_VARIABLE _r4f)
if(NOT _r4f EQUAL 5 OR NOT _e4f MATCHES "cannot be combined")
    fail("4: --kick-bass with --drums-follow-parts exits ${_r4f} (want 5): ${_e4f}")
endif()
execute_process(COMMAND "${EXE}" --help OUTPUT_VARIABLE _h4 ERROR_VARIABLE _h4e RESULT_VARIABLE _rh)
if(NOT "${_h4}${_h4e}" MATCHES "--kick-bass \\[--bass-budget N\\]")
    fail("4: the help does not name --kick-bass [--bass-budget N]")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "beat_feel: ${_failures} failure(s)")
endif()
message("beat_feel: OK")
