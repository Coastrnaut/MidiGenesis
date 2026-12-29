# MG-1724 backlog.cap_0265.ac01_run_album_bible_track_list_request: `studio album create` with --tracks / --track-titles
# writes the album bible and the planned track list in one command (cmake -P, offline, midigenesis_ws only).
#  - --title, --keys and --tracks 4 -> outcome created, 4 tracks stored, track_list t1..t4 with keys cycled, tempo 120,
#    slots opener/up/down/closer with energies 0.6, 0.8, 0.4 and 0.5;
#  - --track-titles "Intro,Rise,Fall" -> 3 tracks with those titles;
#  - refusals (exit 2, nothing stored): --tracks 0, --tracks 17, --tracks 2 with three titles, --tracks with --file;
#  - without --tracks the output has no track_list and the album has 0 tracks (unchanged behaviour).
# Inputs: -DWS= -DSONG= (an MGL song to import) -DALBUM= (an mg.album/1 file) -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run out_var want_rc)
    execute_process(COMMAND "${WS}" ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL want_rc)
        message(FATAL_ERROR "exit ${_rc}, want ${want_rc}: ${ARGN}\n${_out}${_err}")
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()
macro(expect json want what)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" ${ARGN})
    if(NOT _v STREQUAL "${want}")
        fail("${what}: got '${_v}', want '${want}' ${_e}")
    endif()
endmacro()
function(project dir)
    run(_o 0 import "${SONG}" --into "${dir}" --json)
endfunction()

# Four planned tracks.
project("${WORK}/four")
run(_j 0 studio album create --project "${WORK}/four" --title Demo --keys "C_major,A_minor" --tracks 4 --json)
expect("${_j}" "created" "outcome" result outcome)
expect("${_j}" "4" "stored tracks" result album tracks)
string(JSON _n LENGTH "${_j}" result track_list)
if(NOT _n EQUAL 4)
    fail("track_list length ${_n}")
endif()
set(_i 0)
foreach(_want "t1|Track 1|C major|opener|0.6" "t2|Track 2|A minor|up|0.8" "t3|Track 3|C major|down|0.4" "t4|Track 4|A minor|closer|0.5")
    string(REPLACE "|" ";" _w "${_want}")
    list(GET _w 0 _id)
    list(GET _w 1 _title)
    list(GET _w 2 _key)
    list(GET _w 3 _slot)
    list(GET _w 4 _energy)
    expect("${_j}" "${_id}" "id ${_i}" result track_list ${_i} id)
    expect("${_j}" "${_title}" "title ${_i}" result track_list ${_i} title)
    expect("${_j}" "${_key}" "key ${_i}" result track_list ${_i} key)
    expect("${_j}" "${_slot}" "slot ${_i}" result track_list ${_i} slot)
    expect("${_j}" "120" "tempo ${_i}" result track_list ${_i} tempo)
    string(JSON _v ERROR_VARIABLE _e GET "${_j}" result track_list ${_i} energy)
    if(NOT _v EQUAL _energy)  # as numbers: the text may hold more digits
        fail("energy ${_i}: got '${_v}', want ${_energy} ${_e}")
    endif()
    math(EXPR _i "${_i} + 1")
endforeach()

# Titles.
project("${WORK}/titles")
run(_j 0 studio album create --project "${WORK}/titles" --title Demo --keys "D_major" --track-titles "Intro, Rise,Fall" --json)
expect("${_j}" "3" "stored tracks" result album tracks)
expect("${_j}" "Rise" "title 2" result track_list 1 title)
expect("${_j}" "D major" "key 3" result track_list 2 key)

# Refusals: nothing stored.
project("${WORK}/refuse")
run(_j 2 studio album create --project "${WORK}/refuse" --title Demo --keys "C_major" --tracks 0 --json)
run(_j 2 studio album create --project "${WORK}/refuse" --title Demo --keys "C_major" --tracks 17 --json)
run(_j 2 studio album create --project "${WORK}/refuse" --title Demo --keys "C_major" --tracks 2 --track-titles "A,B,C" --json)
run(_j 2 studio album create --project "${WORK}/refuse" --file "${ALBUM}" --tracks 2 --json)

# Unchanged without --tracks.
run(_j 0 studio album create --project "${WORK}/refuse" --title Demo --keys "C_major" --json)
expect("${_j}" "0" "no tracks" result album tracks)
string(JSON _t ERROR_VARIABLE _e TYPE "${_j}" result track_list)
if(_e STREQUAL "NOTFOUND" OR _e STREQUAL "")
    fail("track_list present without --tracks: ${_t}")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "studio_album_create_tracks: ${_failures} failure(s)")
endif()
message(STATUS "studio_album_create_tracks: OK")
