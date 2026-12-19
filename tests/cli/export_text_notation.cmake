# MG-1524 backlog.cap_0173.ac03_export_lilypond_and_abc: `midigenesis export --dir --text-notation` writes score.abc and
# score.ly. The ABC file has its header (X T M L Q K, one K:) and the product's ABC reader reads back every pitched note
# at its place and length on the sixteenth grid; the LilyPond file has balanced blocks and full bars, and is engraved
# when LilyPond is installed (LILYPOND set), else checked by structure only. Without the option the bundle keeps its
# bytes and has no notation files. A song with no pitched notes and a bar that is not whole sixteenths are refused
# (exit 6, nothing written).
# cmake -DTOOL=<mg_core_tests> -DCLI=<midigenesis> -DWORK=<dir> [-DLILYPOND=<lilypond>] -P export_text_notation.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST export_text_notation)
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/with" "${WORK}/without" "${WORK}/changes" "${WORK}/refused")

# A project file with its own key, metres and tempos (480 ticks per quarter note).
function(tn_project path key meters tempos tracks)
    set(_body "{\"chords\":[],\"key\":${key},\"keyChanges\":[],\"metadata\":{},\"motifs\":[],\"nextId\":900,\"schema\":\"midigenesis.composition\",\"schemaVersion\":1,\"sections\":[{\"bars\":4,\"energy\":0.5,\"label\":\"a\",\"locked\":false,\"startBar\":0,\"tension\":0.5,\"type\":\"a\"}],\"seed\":1,\"time\":{\"meters\":[${meters}],\"ppq\":480,\"tempos\":[${tempos}]},\"title\":\"Notation song\",\"tracks\":[${tracks}]}")
    string(SHA256 _sha "${_body}")
    set(_ps_text "{\"contentSha256\":\"${_sha}\",\"format\":\"midigenesis.project\",\"formatVersion\":1}\n${_body}")
    file(CONFIGURE OUTPUT "${path}" CONTENT "@_ps_text@" @ONLY NEWLINE_STYLE UNIX)
endfunction()

# D minor, 3/4, 96 BPM. The lead has a note tied over a bar line, two overlapping notes (a second voice) and a note off
# the sixteenth grid; the bass is low (bass clef); the drums are left out.
ps_track(_lead 10 Lead lead 0 80 false
    "[1,0,480,62,90,0,false,\"\"],[2,480,480,65,90,0,false,\"\"],[3,960,960,69,90,0,false,\"\"],[4,1920,480,67,90,0,false,\"\"],[5,1920,960,64,90,0,false,\"\"],[6,2900,470,70,90,0,false,\"\"]" "")
ps_track(_bass 11 Bass bass 1 33 false "[7,0,1440,38,80,0,false,\"\"],[8,1440,1440,41,80,0,false,\"\"],[9,2880,1440,45,80,0,false,\"\"]" "")
ps_track(_drums 12 Drums drums 9 0 false "[10,0,120,36,100,0,false,\"\"],[11,1440,120,36,100,0,false,\"\"]" "")
tn_project("${WORK}/song.mgproj" "{\"scale\":\"minor\",\"tonic\":2}" "{\"bar\":0,\"denominator\":4,\"numerator\":3}"
           "{\"microsPerQuarter\":625000,\"tick\":0}" "${_lead},${_bass},${_drums}")

execute_process(COMMAND "${CLI}" export "${WORK}/song.mgproj" --dir "${WORK}/with" --name song --no-audio --text-notation
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 300)
ps_check("the export with --text-notation failed (${_rc}): ${_out}${_err}" _rc EQUAL 0)
execute_process(COMMAND "${CLI}" export "${WORK}/song.mgproj" --dir "${WORK}/without" --name song --no-audio
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _plain ERROR_VARIABLE _err TIMEOUT 300)
ps_check("the export without the option failed (${_rc}): ${_plain}${_err}" _rc EQUAL 0)
set(_with "${WORK}/with/song")
ps_check("score.abc is missing" EXISTS "${_with}/score.abc")
ps_check("score.ly is missing" EXISTS "${_with}/score.ly")
ps_check("no text_notation line: ${_out}" "${_out}" MATCHES "text_notation: score.ly score.abc voices=3 moved_to_grid=[1-9][0-9]* drums_left_out=1 key_changed=0")
ps_check("the export without the option wrote notation files" NOT EXISTS "${WORK}/without/song/score.abc")
ps_check("the export without the option wrote notation files" NOT EXISTS "${WORK}/without/song/score.ly")
ps_check("the export without the option printed a text_notation line" NOT "${_plain}" MATCHES "text_notation:")

# The files the two exports share are the same bytes; manifest.json lists the extra files and differs.
ps_tree(_a "${_with}")
ps_tree(_b "${WORK}/without/song")
list(FILTER _a EXCLUDE REGEX "^(score\\.abc|score\\.ly|manifest\\.json)=")
list(FILTER _b EXCLUDE REGEX "^manifest\\.json=")
string(JOIN "|" _a ${_a})
string(JOIN "|" _b ${_b})
ps_check("the shared files differ:\n with    ${_a}\n without ${_b}" "${_a}" STREQUAL "${_b}")

file(READ "${_with}/score.abc" _abc)
ps_check("score.abc has no key D minor" "${_abc}" MATCHES "\nK:Dm\n")
ps_check("score.abc has no 3/4 metre" "${_abc}" MATCHES "\nM:3/4\n")
ps_check("score.abc has no tempo 96" "${_abc}" MATCHES "\nQ:1/4=96\n")
ps_check("score.abc has no tie" "${_abc}" MATCHES "- ")
ps_check("score.abc has a drum part" NOT "${_abc}" MATCHES "Drums")
file(READ "${_with}/score.ly" _ly)
ps_check("score.ly has no D minor key" "${_ly}" MATCHES "\\\\key d \\\\minor")
ps_check("score.ly has no bass clef" "${_ly}" MATCHES "\\\\clef bass")
ps_check("score.ly has no tie" "${_ly}" MATCHES "~")

execute_process(COMMAND "${TOOL}" notation_text_check abc "${_with}/score.abc" "${WORK}/song.mgproj"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 120)
ps_check("score.abc check failed: ${_o}${_e}" _rc EQUAL 0)
execute_process(COMMAND "${TOOL}" notation_text_check ly "${_with}/score.ly" RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 120)
ps_check("score.ly check failed: ${_o}${_e}" _rc EQUAL 0)

# Metre and tempo changes: 4/4 at 120 BPM, then 3/4 at 90 BPM from bar 2.
ps_track(_line 10 Piano piano 0 0 false "[1,0,1920,60,90,0,false,\"\"],[2,1920,1440,62,90,0,false,\"\"]" "")
tn_project("${WORK}/changes.mgproj" "{\"scale\":\"major\",\"tonic\":7}"
           "{\"bar\":0,\"denominator\":4,\"numerator\":4},{\"bar\":1,\"denominator\":4,\"numerator\":3}"
           "{\"microsPerQuarter\":500000,\"tick\":0},{\"microsPerQuarter\":666667,\"tick\":1920}" "${_line}")
execute_process(COMMAND "${CLI}" export "${WORK}/changes.mgproj" --dir "${WORK}/changes" --name song --no-audio --text-notation
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 300)
ps_check("the export with changes failed (${_rc}): ${_o}${_e}" _rc EQUAL 0)
file(READ "${WORK}/changes/song/score.abc" _abc2)
ps_check("score.abc has no metre change: ${_abc2}" "${_abc2}" MATCHES "\\[M:3/4\\]")
ps_check("score.abc has no tempo change: ${_abc2}" "${_abc2}" MATCHES "\\[Q:1/4=90\\]")
file(READ "${WORK}/changes/song/score.ly" _ly2)
ps_check("score.ly has no metre change" "${_ly2}" MATCHES "\\\\time 3/4")
ps_check("score.ly has no tempo change" "${_ly2}" MATCHES "\\\\tempo 4 = 90")
foreach(_mode abc ly)
    if(_mode STREQUAL "abc")
        set(_args abc "${WORK}/changes/song/score.abc" -)
    else()
        set(_args ly "${WORK}/changes/song/score.ly")
    endif()
    execute_process(COMMAND "${TOOL}" notation_text_check ${_args} RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 120)
    ps_check("the ${_mode} check of the song with changes failed: ${_o}${_e}" _rc EQUAL 0)
endforeach()

# LilyPond engraves both scores when it is installed.
if(LILYPOND)
    foreach(_dir with changes)
        execute_process(COMMAND "${LILYPOND}" --loglevel=ERROR -o "${WORK}/${_dir}/engraved" "${WORK}/${_dir}/song/score.ly"
                        RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 300)
        ps_check("LilyPond reports errors for ${_dir}: ${_o}${_e}" _rc EQUAL 0 AND NOT "${_e}" MATCHES "error")
    endforeach()
    message(STATUS "lilypond: engraved")
else()
    message(STATUS "lilypond: not installed, structural check only")
endif()

# Refusals write nothing.
ps_track(_only 12 Drums drums 9 0 false "[1,0,120,36,100,0,false,\"\"]" "")
tn_project("${WORK}/drums.mgproj" "{\"scale\":\"major\",\"tonic\":0}" "{\"bar\":0,\"denominator\":4,\"numerator\":4}"
           "{\"microsPerQuarter\":500000,\"tick\":0}" "${_only}")
ps_track(_odd 10 Lead lead 0 0 false "[1,0,120,60,90,0,false,\"\"]" "")
tn_project("${WORK}/meter.mgproj" "{\"scale\":\"major\",\"tonic\":0}" "{\"bar\":0,\"denominator\":32,\"numerator\":3}"
           "{\"microsPerQuarter\":500000,\"tick\":0}" "${_odd}")
foreach(_case drums:notation.empty meter:notation.meter)
    string(REPLACE ":" ";" _parts "${_case}")
    list(GET _parts 0 _song)
    list(GET _parts 1 _code)
    execute_process(COMMAND "${CLI}" export "${WORK}/${_song}.mgproj" --dir "${WORK}/refused/${_song}" --name song --no-audio --text-notation
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e TIMEOUT 300)
    ps_check("${_song}: expected exit 6, got ${_rc}: ${_o}${_e}" _rc EQUAL 6)
    ps_check("${_song}: the message does not name ${_code}: ${_e}" "${_e}" MATCHES "\\[${_code}\\]")
    ps_check("${_song}: the refused export left a bundle" NOT EXISTS "${WORK}/refused/${_song}/song")
endforeach()
message(STATUS "export_text_notation: OK")
