cmake_minimum_required(VERSION 3.25)
# MG-3852 cli.studio_part_context_section: `studio part alternatives --context --context-section N` hands the chosen section
# to the library's region regeneration (MG-2208) and each version names the section and the window read; the library's
# refusals keep their code (regen.context_section, regen.context_required) and exit 5 with nothing written; without the
# options no version row has the new members. Inputs: -DCORE= (midigenesis_studio_core) -DWORK=
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/song.mgl" "MGL 1
COMPOSITION \"Context routes\"
KEY C_MAJOR
TEMPO 110
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
SECTION C 4 BARS
HARMONY main { C | F | G | C | Am | F | G | C | C | F | G | C }
THEME HOOK { MOTIF C5 E5 G5 E5 D5 C5; RHYTHM 1/4 1/4 1/4 1/4 1/2 1/2 }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; FOLLOW HARMONY main; REGISTER C4..C6; IN B { MUTE } }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; FOLLOW HARMONY main; REGISTER C2..C3 }
")
set(_song "${WORK}/song.mgl")
# The lead's track id: the first track of the song the snapshot writes (`studio snapshot --out song.json`).
execute_process(COMMAND "${CORE}" studio snapshot --input "${_song}" --out "${WORK}/song.json" --json OUTPUT_VARIABLE _snap ERROR_VARIABLE _err
                RESULT_VARIABLE _rc TIMEOUT 120)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "snapshot exit ${_rc}: ${_err}")
endif()
file(READ "${WORK}/song.json" _songJson)
string(JSON _track ERROR_VARIABLE _e GET "${_songJson}" tracks 0 id)
string(JSON _trackName ERROR_VARIABLE _e2 GET "${_songJson}" tracks 0 name)
if(_e OR NOT _trackName STREQUAL "LEAD")
    message(FATAL_ERROR "no lead track id in the snapshot's song: ${_e} ${_trackName}")
endif()

function(alternatives out_var rc_var)
    execute_process(COMMAND "${CORE}" studio part alternatives --track ${_track} --start-bar 8 --end-bar 12 --n 1 --input "${_song}" --dry-run --json ${ARGN}
                    OUTPUT_VARIABLE _o ERROR_VARIABLE _er RESULT_VARIABLE _r TIMEOUT 300)
    set(${out_var} "${_o}" PARENT_SCOPE)
    set(${rc_var} "${_r}" PARENT_SCOPE)
endfunction()

# 1. Section 1 as context: each version names it and the window is its bars (0 .. 4 bars of 1920 ticks at PPQ 480).
alternatives(_out _rc --context --context-section 1)
if(NOT _rc EQUAL 0)
    fail("--context --context-section 1 exited ${_rc}: ${_out}")
else()
    string(JSON _s ERROR_VARIABLE _e GET "${_out}" result versions 0 context_section)
    string(JSON _b ERROR_VARIABLE _e2 GET "${_out}" result versions 0 context_window begin)
    string(JSON _w ERROR_VARIABLE _e3 GET "${_out}" result versions 0 context_window end)
    if(_e OR _e2 OR _e3 OR NOT _s EQUAL 1 OR NOT _b EQUAL 0 OR _w LESS_EQUAL _b)
        fail("version 0 does not name section 1 and its window: ${_out}")
    endif()
    string(JSON _hctx GET "${_out}" result versions 0 event_hash)
endif()

# 2. Without the options: no new member (the rows are as before); the context arm alone names no section.
alternatives(_plain _rc)
if(NOT _rc EQUAL 0)
    fail("plain alternatives exited ${_rc}: ${_plain}")
else()
    string(JSON _s ERROR_VARIABLE _e GET "${_plain}" result versions 0 context_section)
    if(NOT _e)
        fail("a plain version carries context_section")
    endif()
    string(JSON _hplain GET "${_plain}" result versions 0 event_hash)
    # A dropped section is caught by the missing context_section member of step 1 (the notes may agree by chance).
    if(DEFINED _hctx AND _hplain STREQUAL _hctx)
        message(STATUS "note: section 1 and no context give the same notes for this song")
    endif()
endif()
alternatives(_arm _rc --context)
if(NOT _rc EQUAL 0)
    fail("--context alone exited ${_rc}: ${_arm}")
else()
    string(JSON _s ERROR_VARIABLE _e GET "${_arm}" result versions 0 context_section)
    if(NOT _e)
        fail("--context alone names a section")
    endif()
endif()

# 3. Refusals keep the library code, exit 5.
foreach(_case "regen.context_section|--context|--context-section|9" "regen.context_section|--context|--context-section|3"
              "regen.context_section|--context|--context-section|0" "regen.context_required|--context-section|1"
              "studio.validation.part|--context|--context-section|x")
    string(REPLACE "|" ";" _parts "${_case}")
    list(POP_FRONT _parts _code)
    alternatives(_err_out _rc ${_parts})
    if(NOT _rc EQUAL 5)
        fail("${_parts}: exit ${_rc}, expected 5: ${_err_out}")
    endif()
    string(FIND "${_err_out}" "\"${_code}\"" _at)
    if(_at LESS 0)
        fail("${_parts}: code ${_code} not shown: ${_err_out}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.studio_part_context_section: ${_failures} failure(s)")
endif()
message(STATUS "cli.studio_part_context_section: OK")
