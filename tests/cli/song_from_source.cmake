# MG-1418 cli.song_from_source: `midigenesis song-from-source` builds a song from an 8-bar source and a section plan;
# --no-transitions leaves out the planned fills and pickups only (AC-2 reachable). Exit code decides (FATAL_ERROR on
# failure). Written, not run (owner direction 2026-12-12).
#   1. an 8-bar source from `midigenesis generate --bars 8`, a three-section plan with a fill and a pickup join;
#   2. the build exits 0, writes a project of 24 bars and says transitions=on; the same build twice is byte-identical;
#   3. with --no-transitions it exits 0, says transitions=off and names each join left out; the two songs differ;
#   4. a plan whose bars are not whole sources or a plan file that is not a sections object exits 5;
#   5. --out naming the source or the plan, also by another spelling, exits 2 and leaves both as they were (MG-1387).
#   cmake -DEXE=<midigenesis> -DWORK=<scratch dir> -P song_from_source.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v EXE WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "song_from_source: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

execute_process(COMMAND "${EXE}" generate --preset pop --seed 11 --bars 8 --out "${WORK}/source.mid" --project "${WORK}/source.mgproj"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rs)
if(NOT _rs EQUAL 0)
    message(FATAL_ERROR "song_from_source: could not make the 8-bar source (exit ${_rs})")
endif()
file(WRITE "${WORK}/plan.json" [=[{"preset": "pop", "seed": 3, "sections": [
  {"label": "intro", "type": "intro", "bars": 8, "energy": 0.4, "roles": ["Drums", "Bass", "Piano"], "carries_source": true},
  {"label": "verse", "type": "verse", "bars": 8, "energy": 0.6, "roles": ["Drums", "Bass", "Piano", "Lead"], "transition_in": "fill"},
  {"label": "chorus", "type": "chorus", "bars": 8, "energy": 0.9, "roles": ["Drums", "Bass", "Piano", "Lead"], "transition_in": "pickup"}]}]=])

foreach(_n a b)
    execute_process(COMMAND "${EXE}" song-from-source "${WORK}/source.mgproj" --plan "${WORK}/plan.json" --out "${WORK}/${_n}.mgproj"
                    OUTPUT_VARIABLE _o_${_n} ERROR_QUIET RESULT_VARIABLE _r_${_n})
endforeach()
if(NOT _r_a EQUAL 0 OR NOT _r_b EQUAL 0)
    fail("2: song-from-source exits ${_r_a}/${_r_b} (want 0)")
else()
    if(NOT _o_a MATCHES "bars=24 " OR NOT _o_a MATCHES "transitions=on")
        fail("2: unexpected summary: ${_o_a}")
    endif()
    file(SHA256 "${WORK}/a.mgproj" _ha)
    file(SHA256 "${WORK}/b.mgproj" _hb)
    if(NOT _ha STREQUAL _hb)
        fail("2: two builds of the same plan differ")
    endif()
endif()

execute_process(COMMAND "${EXE}" song-from-source "${WORK}/source.mgproj" --plan "${WORK}/plan.json" --no-transitions
                        --out "${WORK}/off.mgproj" OUTPUT_VARIABLE _o_off ERROR_QUIET RESULT_VARIABLE _r_off)
if(NOT _r_off EQUAL 0)
    fail("3: --no-transitions exits ${_r_off}")
else()
    if(NOT _o_off MATCHES "transitions=off" OR NOT _o_off MATCHES "left out \\(transitions off\\)")
        fail("3: the summary does not report the joins left out: ${_o_off}")
    endif()
    file(SHA256 "${WORK}/off.mgproj" _hoff)
    if(_hoff STREQUAL _ha)
        fail("3: the song without transitions equals the song with them")
    endif()
endif()

file(WRITE "${WORK}/bad_bars.json" [=[{"sections": [{"label": "a", "bars": 0, "roles": ["Bass"]}]}]=])
file(WRITE "${WORK}/bad_shape.json" [=[{"plan": []}]=])
foreach(_bad bad_bars bad_shape)
    execute_process(COMMAND "${EXE}" song-from-source "${WORK}/source.mgproj" --plan "${WORK}/${_bad}.json" --out "${WORK}/${_bad}.mgproj"
                    OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rb)
    if(NOT _rb EQUAL 5 OR EXISTS "${WORK}/${_bad}.mgproj")
        fail("4: ${_bad} exits ${_rb} (want 5, no file)")
    endif()
endforeach()

file(SHA256 "${WORK}/source.mgproj" _source_before)
file(SHA256 "${WORK}/plan.json" _plan_before)
foreach(_case "source=source.mgproj" "source=./source.mgproj" "plan=plan.json" "plan=./plan.json")
    string(REPLACE "=" ";" _parts "${_case}")
    list(GET _parts 0 _what)
    list(GET _parts 1 _out)
    execute_process(COMMAND "${EXE}" song-from-source source.mgproj --plan plan.json --out "${_out}" WORKING_DIRECTORY "${WORK}"
                    OUTPUT_QUIET ERROR_VARIABLE _es RESULT_VARIABLE _rs)
    file(SHA256 "${WORK}/source.mgproj" _source_after)
    file(SHA256 "${WORK}/plan.json" _plan_after)
    if(NOT _rs EQUAL 2 OR NOT _es MATCHES "--out names the ${_what} file" OR NOT _source_after STREQUAL _source_before
       OR NOT _plan_after STREQUAL _plan_before)
        fail("5: --out ${_out} names the ${_what}: exit ${_rs} (want 2, both files unchanged): ${_es}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "song_from_source: ${_failures} failure(s)")
endif()
message("song_from_source: OK")
