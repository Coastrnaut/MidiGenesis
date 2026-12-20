# MG-2045 cli.studio_melody_motifs_shared: `studio melody motifs --json` on a planted song that plays one theme on two
# parts lists that theme under `shared` (same rhythm and the same intervals, 4 3 -3), with `shared_truncated` false and
# the existing keys unchanged (all under the envelope's `result`); with --track the list is empty. The list comes from the same builder as MCP score.motifs
# (mcp.score_motifs_shared compares that one with the core list). Inputs: -DCORE= (midigenesis_studio_core) -DWORK=
cmake_minimum_required(VERSION 3.25)
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(ENV{QT_QPA_PLATFORM} offscreen)
file(WRITE "${WORK}/song.mgl" "MGL 1
COMPOSITION \"Shared hook\"
KEY C_MAJOR
TEMPO 110
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK ECHO { ROLE PAD; THEME HOOK }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
")
execute_process(COMMAND "${CORE}" studio melody motifs --input "${WORK}/song.mgl" --json
                OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 120)
if(NOT _rc EQUAL 0)
    fail("exit ${_rc}: ${_err}")
else()
    foreach(k schema figure_notes ostinato_min_run tracks motifs ostinatos outcome note shared shared_truncated)
        string(JSON _t ERROR_VARIABLE _e TYPE "${_out}" result ${k})
        if(_e)
            fail("key ${k} missing")
        endif()
    endforeach()
    string(JSON _n LENGTH "${_out}" result shared)
    string(JSON _trunc GET "${_out}" result shared_truncated)
    if(_n LESS 1)
        fail("no shared motif listed")
    endif()
    if(NOT _trunc STREQUAL "OFF" AND NOT _trunc STREQUAL "false")
        fail("shared_truncated is ${_trunc}")
    endif()
    set(_found 0)
    if(_n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(i RANGE ${_last})
            string(JSON _iv GET "${_out}" result shared ${i} intervals)
            string(JSON _np LENGTH "${_out}" result shared ${i} parts)
            string(REGEX REPLACE "[ \n\r\t]" "" _iv "${_iv}")
            if(_iv STREQUAL "[4,3,-3]" AND _np GREATER_EQUAL 2)
                set(_found 1)
            endif()
        endforeach()
    endif()
    if(NOT _found)
        fail("the theme (intervals 4 3 -3) is not listed as shared by two parts: ${_out}")
    endif()
endif()
execute_process(COMMAND "${CORE}" studio melody motifs --input "${WORK}/song.mgl" --track 0 --json
                OUTPUT_VARIABLE _one ERROR_VARIABLE _err RESULT_VARIABLE _rc TIMEOUT 120)
if(NOT _rc EQUAL 0)
    fail("--track 0 exit ${_rc}: ${_err}")
else()
    string(JSON _n1 LENGTH "${_one}" result shared)
    if(NOT _n1 EQUAL 0)
        fail("--track 0 lists ${_n1} shared motifs")
    endif()
endif()
if(_failures GREATER 0)
    message(FATAL_ERROR "studio_melody_motifs_shared: ${_failures} failures")
endif()
message(STATUS "studio_melody_motifs_shared: OK")
