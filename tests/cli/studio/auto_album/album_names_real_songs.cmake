# MG-4262 cli.album_names_real_songs: an album names only songs that were made, and what the compiler warns about reaches the person
# (midigenesis_ws, offline, made-up songs).
#  - refused: `studio auto album` with one bad text, two bad texts, a text without a part, and as a dry run: exit 5, orch.auto.loop.plan, every
#    bad track with its line and the compiler's message; no branch and no album is written. An empty text: exit 4,
#    studio.parse.album_brief, refused before any text is compiled.
#  - warned: a song whose bass is silent and one whose bass another engine plays, through `album add-track` (JSON and text),
#    `studio album add-track`, `studio auto run` and `studio auto album`.
#  - quiet: a good song through the same commands has no warning and none of the new fields, except the number 0 of `album add-track`.
#  - number: `album add-track` always says how many swaps there are; the three studio answers never do, because E29, E31 and E32 record them.
# Inputs: -DWS= -DWORK=
cmake_minimum_required(VERSION 3.25)

set_property(GLOBAL PROPERTY failures 0)
function(fail msg)
    message(STATUS "FAIL: ${msg}")
    get_property(_n GLOBAL PROPERTY failures)
    math(EXPR _n "${_n} + 1")
    set_property(GLOBAL PROPERTY failures ${_n})
endfunction()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# Runs the program; `out` is what it writes, `rc` its exit code.
macro(ws)
    execute_process(COMMAND "${WS}" ${ARGN} OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc WORKING_DIRECTORY "${WORK}")
endmacro()
# The value at this place of the last answer; empty when it is not there.
macro(value var)
    string(JSON ${var} ERROR_VARIABLE _e GET "${out}" ${ARGN})
    if(_e)
        set(${var} "")
    endif()
endmacro()
function(expect_exit code what)
    if(NOT rc EQUAL ${code})
        fail("${what}: exit ${rc}, want ${code}: ${err}")
    endif()
endfunction()
# The variable `var` holds text that fits (or does not fit) the pattern.
function(expect_text var pattern what)
    if(NOT "${${var}}" MATCHES "${pattern}")
        fail("${what}: '${${var}}' has no '${pattern}'")
    endif()
endfunction()
function(expect_no_text var pattern what)
    if("${${var}}" MATCHES "${pattern}")
        fail("${what}: '${CMAKE_MATCH_0}' is there")
    endif()
endfunction()

# A song of eight bars with this bass; written to NAME.mgl.
function(song name bass)
    file(WRITE "${WORK}/${name}.mgl" "MGL 1
COMPOSITION \"${name}\"
KEY G_MAJOR
TEMPO 120
METER 4/4
SECTION A 4 BARS { TYPE VERSE }
SECTION B 4 BARS { TYPE CHORUS }
HARMONY main { G | Em | C | D }
TRACK BASS { ${bass} }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
")
endfunction()
song(good "ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3")
song(start "ENGINE bass_octave; ROLE BASS; REGISTER C2..C3")
song(silent "ENGINE bass_root_fifth; ROLE BASS; REGISTER C#2..C#2")
song(swapped "ENGINE bass_walking; ROLE BASS; REGISTER C2..G2")
file(WRITE "${WORK}/bad.mgl" "MGL 1\nCOMPOSITION \"bad\"\nKEY G_MAJOR\nSECTION A 4 BARS\nHARMONY main { H7 }\n")
file(WRITE "${WORK}/no_part.mgl" "MGL 1\n")

# Writes NAME.json, an album of the two songs FIRST and SECOND.
function(brief name first second)
    foreach(_song first second)
        file(READ "${WORK}/${${_song}}.mgl" _text)
        string(REPLACE "\"" "\\\"" _text "${_text}")
        string(REPLACE "\n" "\\n" ${_song} "${_text}")
    endforeach()
    file(WRITE "${WORK}/${name}.json" "{\"schema\": \"mg.auto.album_brief/1\", \"album\": {\"schema\": \"mg.album/1\", \"title\": \"Two\", \"concept\": \"made up\",
\"bible\": {\"motifs\": [], \"harmonic_signature\": \"\", \"palette\": [], \"tempo_band\": {\"min\": 60, \"max\": 180}, \"keys\": [\"G major\"]},
\"arc_template\": \"classic-v1\", \"margin\": 0.05, \"tracks\": [
{\"id\": \"t1\", \"title\": \"First\", \"key\": \"G major\", \"tempo\": 120, \"energy\": 0.5},
{\"id\": \"t2\", \"title\": \"Second\", \"key\": \"G major\", \"tempo\": 120, \"energy\": 0.5}]},
\"plans\": {\"t1\": \"${first}\", \"t2\": \"${second}\"}}")
endfunction()
# A new project in the folder NAME; its own song is not one of the album.
macro(project name)
    ws(import "${WORK}/start.mgl" --into "${WORK}/${name}" --json)
    expect_exit(0 "project ${name}")
endmacro()
set(_run --provider offline --seed 1 --stop "{\"max_iterations\":1}" --clock 2026-01-01T00:00:00Z --json)
macro(auto_album dir name)
    ws(studio auto album --project "${WORK}/${dir}" --album-brief "${WORK}/${name}.json" ${_run} ${ARGN})
endmacro()

# ---- refused ----
project(refused)
ws(studio branch list --project "${WORK}/refused" --json)
string(JSON _branches GET "${out}" result branches)
# refusal WHAT FIRST SECOND PATTERN [OPTIONS]: the run is refused with this message and nothing is written.
function(refusal what first second pattern)
    brief("${what}" ${first} ${second})
    file(SHA256 "${WORK}/refused/workspace.sqlite" _store)
    auto_album(refused "${what}" ${ARGN})
    file(SHA256 "${WORK}/refused/workspace.sqlite" _store_after)
    if(NOT _store_after STREQUAL _store)
        fail("${what}: the refused run changed the file of the workspace")
    endif()
    expect_exit(5 "${what}")
    value(_code error code)
    expect_text(_code "^orch[.]auto[.]loop[.]plan$" "${what}: code")
    value(_message error message)
    expect_text(_message "${pattern}" "${what}: message")
    expect_text(_message "Nothing was written[.]$" "${what}: message")
    ws(studio branch list --project "${WORK}/refused" --json)
    value(_now result branches)
    if(NOT _now STREQUAL _branches)
        fail("${what}: the refused run wrote branches")
    endif()
    ws(album show "${WORK}/refused")
    expect_text(out "no album yet" "${what}: no album")
endfunction()
refusal(second good bad "^track t2 \"Second\" [(]line 5[)]: .mgl[.]parse[.]bad_chord. .*H7")
refusal(both bad bad "^track t1 \"First\" [(]line 5[)]: .*; track t2 \"Second\" [(]line 5[)]: ")
refusal(no_part no_part good "^track t1 \"First\": .orch[.]auto[.]loop[.]no_part. ")
refusal(dry good bad "^track t2 \"Second\" " --dry-run)
# An empty text: the brief itself is refused (studio.parse.album_brief, exit 4 = kParse) before any text is compiled.
file(WRITE "${WORK}/empty.mgl" "")
brief(empty empty good)
file(SHA256 "${WORK}/refused/workspace.sqlite" _store)
auto_album(refused empty)
file(SHA256 "${WORK}/refused/workspace.sqlite" _store_after)
if(NOT _store_after STREQUAL _store)
    fail("empty: the refused run changed the file of the workspace")
endif()
expect_exit(4 "empty")
value(_code error code)
expect_text(_code "^studio[.]parse[.]album_brief$" "empty: code")
value(_message error message)
expect_no_text(_message "mgl[.]" "empty: refused before the texts are compiled")
ws(studio branch list --project "${WORK}/refused" --json)
value(_now result branches)
if(NOT _now STREQUAL _branches)
    fail("empty: the refused run wrote branches")
endif()

# ---- warned and quiet ----
# The warning of the compiler and the entry of the list; `none` for the good song.
set(_warning_silent "mgl[.]compile[.]engine_fallback: .*BASS.* silent")
# the compiler's sentence (add-track) or the one of the shared list (auto run, auto album)
set(_warning_swapped "mgl[.]compile[.]engine_fallback: .*BASS.* (written by fallback engine|played)")
function(expect_warning what name silent_flag)
    if("${name}" STREQUAL "good")
        expect_no_text(out "engine_swaps|track_warnings|missing_tracks|engine_fallback" "${what}")
    else()
        value(_text warnings 0)
        expect_text(_text "${_warning_${name}}" "${what}: warning")
        value(_silent ${ARGN} 0 silent)
        if(NOT "${_silent}" STREQUAL "${silent_flag}")
            fail("${what}: engine_swaps 0 silent is '${_silent}', want ${silent_flag}")
        endif()
    endif()
endfunction()
# `album add-track` gives the number of swaps, 0 for the good song.
function(expect_number what name)
    set(_want 0)
    if(NOT "${name}" STREQUAL "good")
        string(JSON _want ERROR_VARIABLE _e LENGTH "${out}" engine_swaps)
    endif()
    value(_number engine_swap_count)
    if(NOT "${_number}" STREQUAL "${_want}")
        fail("${what}: engine_swap_count is '${_number}', want ${_want}")
    endif()
endfunction()
file(WRITE "${WORK}/album.json" "{\"schema\": \"mg.album/1\", \"title\": \"Two\", \"concept\": \"made up\", \"bible\": {\"motifs\": [], \"harmonic_signature\": \"\",
\"palette\": [], \"tempo_band\": {\"min\": 60, \"max\": 180}, \"keys\": [\"G major\"]}, \"arc_template\": \"classic-v1\", \"margin\": 0.05, \"tracks\": []}")
foreach(_case "silent|ON" "swapped|OFF" "good|OFF")
    string(REPLACE "|" ";" _case "${_case}")
    list(GET _case 0 _name)
    list(GET _case 1 _is_silent)
    project(${_name})
    set(_p "${WORK}/${_name}")
    ws(album set "${_p}" --file "${WORK}/album.json" --json)
    expect_exit(0 "${_name}: album set")
    value(_base revision token)

    ws(album add-track "${_p}" --mgl "${WORK}/${_name}.mgl" --id one --base "${_base}" --json)
    expect_exit(0 "${_name}: album add-track")
    expect_warning("${_name}: album add-track" ${_name} ${_is_silent} engine_swaps)
    expect_number("${_name}: album add-track" ${_name})
    value(_base revision token)
    ws(album add-track "${_p}" --mgl "${WORK}/${_name}.mgl" --id two --base "${_base}")
    expect_exit(0 "${_name}: album add-track as text")
    if(_name STREQUAL "good")
        expect_no_text(out "warning" "good: album add-track as text")
    else()
        expect_text(out "\nwarning: ${_warning_${_name}}" "${_name}: album add-track as text")
    endif()

    ws(studio album add-track --project "${_p}" --mgl "${WORK}/${_name}.mgl" --id three --json)
    expect_exit(0 "${_name}: studio album add-track")
    expect_warning("${_name}: studio album add-track" ${_name} ${_is_silent} result engine_swaps)
    expect_no_text(out "engine_swap_count" "${_name}: studio album add-track")

    ws(studio auto run --project "${_p}" --plan "${WORK}/${_name}.mgl" --arm loop ${_run})
    expect_exit(0 "${_name}: studio auto run")
    expect_warning("${_name}: studio auto run" ${_name} ${_is_silent} result engine_swaps)
    expect_no_text(out "engine_swap_count" "${_name}: studio auto run")

    brief(${_name} good ${_name})
    auto_album(${_name} ${_name})
    expect_exit(0 "${_name}: studio auto album")
    expect_warning("${_name}: studio auto album" ${_name} ${_is_silent} result track_warnings 0 engine_swaps)
    expect_no_text(out "engine_swap_count" "${_name}: studio auto album")
    if(NOT _name STREQUAL "good")
        value(_text warnings 0)
        expect_text(_text "^track t2: " "${_name}: studio auto album names the track")
        value(_text result track_warnings 0 track)
        expect_text(_text "^t2$" "${_name}: studio auto album names the track")
    endif()
endforeach()

get_property(_failures GLOBAL PROPERTY failures)
if(_failures GREATER 0)
    message(FATAL_ERROR "album_names_real_songs: ${_failures} failure(s)")
endif()
message(STATUS "album_names_real_songs: OK")
