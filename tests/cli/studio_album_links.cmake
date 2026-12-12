# MG-1234 cli.studio_album_links: `studio album links` through the real executables (cmake -P, offline, 0 USD).
#  - three unrelated tunes that share a hidden inner line, album without bible motifs -> measured, above_chance, links
#    with song, track and bar;
#  - the same tunes without the inner line -> within_chance;
#  - a bible motif is held out, a two-note motif is listed as too short;
#  - an album without songs -> not_measured, no number (exit 0); no album -> ws.album.none (exit 7); unknown revision ->
#    ws.album.token (exit 2); the Qt-free host refuses the command; a second run gives the same bytes.
# Inputs: -DWS= -DCORE= -DALBUMS= (folder with album-empty-bible.json and album-tune.json) -DSONGS= (R6 main songs) -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run exe out_var want_rc)
    execute_process(COMMAND "${exe}" ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT want_rc STREQUAL "any" AND NOT _rc EQUAL want_rc)
        message(FATAL_ERROR "exit ${_rc}, want ${want_rc}: ${ARGN}\n${_out}${_err}")
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(_rc "${_rc}" PARENT_SCOPE)
endfunction()
macro(expect json want what)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" ${ARGN})
    if(NOT _v STREQUAL "${want}")
        fail("${what}: got '${_v}', want '${want}' ${_e}")
    endif()
endmacro()
macro(expect_null json what)
    string(JSON _t ERROR_VARIABLE _e TYPE "${json}" ${ARGN})
    if(NOT _t STREQUAL "NULL")
        fail("${what}: want null, got ${_t} ${_e}")
    endif()
endmacro()

# One project with an album and the given songs (id|file pairs).
function(make_album dir album)
    run("${WS}" _o 0 import "${SONGS}/main-01.mgl" --into "${dir}" --json)
    run("${WS}" _o 0 studio album create --project "${dir}" --file "${album}" --json)
    foreach(_pair ${ARGN})
        string(REPLACE "|" ";" _x "${_pair}")
        list(GET _x 0 _id)
        list(GET _x 1 _file)
        run("${WS}" _o 0 studio album add-track --project "${dir}" --mgl "${_file}" --id ${_id} --json)
    endforeach()
endfunction()

# Three tunes from the same six intervals in different orders, so they share no figure, and one hidden line.
set(_tune_one "C5 C#5 D#5 F#5 F5 D#5 C5 C#5 D#5 F#5 F5 D#5 C5 C#5 D#5 F#5")
set(_tune_two "C5 C#5 C5 D5 C5 D#5 C5 C#5 C5 D5 C5 D#5 C5 C#5 C5 D5")
set(_tune_three "C5 C#5 B4 D5 C#5 D#5 C5 C#5 B4 D5 C#5 D#5 C5 C#5 B4 D5")
set(_hidden "C4 F4 D4 F#4 F4 G4 D4 A4 G4 D#4 F#4 G4 C#4 F#4")
set(_linked "")
set(_unrelated "")
foreach(_song one two three)
    set(_plan "MGL 1
COMPOSITION \"${_song}\"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION ONLY 4 BARS { TYPE VERSE }
THEME TUNE { MOTIF ${_tune_${_song}}; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 }
")
    set(_lead "TRACK LEAD { ROLE LEAD; REGISTER C4..C6; THEME TUNE }\n")
    file(WRITE "${WORK}/plain-${_song}.mgl" "${_plan}${_lead}")
    file(WRITE "${WORK}/linked-${_song}.mgl" "${_plan}THEME HIDDEN { MOTIF ${_hidden}; RHYTHM 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/4 1/2. }
${_lead}TRACK INNER { ROLE PIANO; REGISTER C3..C5; THEME HIDDEN }
")
    list(APPEND _linked "${_song}|${WORK}/linked-${_song}.mgl")
    list(APPEND _unrelated "${_song}|${WORK}/plain-${_song}.mgl")
endforeach()

make_album("${WORK}/linked" "${ALBUMS}/album-empty-bible.json" ${_linked})
run("${WS}" _r 0 studio album links --project "${WORK}/linked" --json)
expect("${_r}" "measured" "linked outcome" result outcome)
expect("${_r}" "above_chance" "linked verdict" result verdict)
expect("${_r}" "mg.album.links/1" "schema" result links schema)
expect("${_r}" "9" "link count" result links link_count)
expect("${_r}" "one" "first place" result links links 0 places 0 song)
expect("${_r}" "INNER" "first place track" result links links 0 places 0 track_name)
string(JSON _rate GET "${_r}" result rate)
string(JSON _over GET "${_r}" result rate_over_chance)
if(NOT _rate GREATER 0 OR NOT _over GREATER 0)
    fail("linked album: rate '${_rate}', over chance '${_over}'")
endif()
run("${WS}" _r2 0 studio album links --project "${WORK}/linked" --json)
if(NOT _r STREQUAL _r2)
    fail("a second run differs")
endif()

make_album("${WORK}/unrelated" "${ALBUMS}/album-empty-bible.json" ${_unrelated})
run("${WS}" _r 0 studio album links --project "${WORK}/unrelated" --json)
expect("${_r}" "measured" "unrelated outcome" result outcome)
expect("${_r}" "within_chance" "unrelated verdict" result verdict)

make_album("${WORK}/bible" "${ALBUMS}/album-tune.json" "two|${SONGS}/main-02.mgl" "three|${SONGS}/main-03.mgl")
run("${WS}" _r 0 studio album links --project "${WORK}/bible" --json)
expect("${_r}" "measured" "bible outcome" result outcome)
expect("${_r}" "TUNE" "first motif" result links motifs 0 name)
expect("${_r}" "ON" "TUNE held out" result links motifs 0 held_out)
expect("${_r}" "OFF" "TWO too short" result links motifs 1 held_out)

make_album("${WORK}/nosongs" "${ALBUMS}/album-empty-bible.json")
run("${WS}" _r 0 studio album links --project "${WORK}/nosongs" --json)
expect("${_r}" "not_measured" "album without songs" result outcome)
foreach(_field rate chance rate_over_chance verdict)
    expect_null("${_r}" "album without songs, ${_field}" result ${_field})
endforeach()

run("${WS}" _o 0 import "${SONGS}/main-01.mgl" --into "${WORK}/noalbum" --json)
run("${WS}" _r 7 studio album links --project "${WORK}/noalbum" --json)
expect("${_r}" "ws.album.none" "no album" error code)
run("${WS}" _r 2 studio album links --project "${WORK}/linked" --album a9-0000000000000000000000000000000000000000000000000000000000000000 --json)
expect("${_r}" "ws.album.token" "unknown revision" error code)
run("${CORE}" _r any studio album links --input "${SONGS}/main-01.mgl" --json)
if(_rc EQUAL 0)
    fail("the Qt-free host must refuse album links")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "studio_album_links: ${_failures} failure(s)")
endif()
message(STATUS "studio_album_links: OK")
