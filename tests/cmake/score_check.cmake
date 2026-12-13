# MG-2117 cli.score_check: what the score of a song lost, as text and as JSON; no file is written and the song stays.
# cmake -DCLI=<midigenesis> -DWORK=<dir> -P score_check.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST score_check)
include("${CMAKE_CURRENT_LIST_DIR}/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

macro(check code)
    execute_process(COMMAND "${CLI}" score-check ${ARGN} WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    ps_check("score-check ${ARGN}: exit ${_rc}, wanted ${code}: ${_out}${_err}" _rc EQUAL ${code})
endmacro()

# Seven notes of another length than the score can write, and one that fits.
set(_notes "[1,0,480,60,80,0,false,\"\"]")
foreach(_i RANGE 1 7)
    math(EXPR _id "${_i} + 1")
    math(EXPR _start "${_i} * 960")
    string(APPEND _notes ",[${_id},${_start},470,62,80,0,false,\"\"]")
endforeach()
ps_track(_pad 20 Pad pad 0 89 false "${_notes}" "")
ps_project("${WORK}/song.mgproj" 4 "" "${_pad}")
file(SHA256 "${WORK}/song.mgproj" _before)

check(0 song.mgproj)
ps_check("the first line is wrong: ${_out}" _out MATCHES "^score notes=8 kept=1 f1=0\\.1250\n")
string(REGEX MATCHALL "lasts 480 instead of 470 ticks" _lines "${_out}")
list(LENGTH _lines _n)
ps_check("${_n} lines of one kind instead of 5: ${_out}" _n EQUAL 5)
ps_check("the rest is not counted: ${_out}" _out MATCHES "loss part 1 \"Pad\": 2 more of the kind note_length")
check(0 song.mgproj --json)
string(JSON _n LENGTH "${_out}" score losses)
ps_check("--json lists ${_n} losses instead of 7" _n EQUAL 7)
file(GLOB _files RELATIVE "${WORK}" "${WORK}/*")
ps_check("files were written: ${_files}" _files STREQUAL "song.mgproj")
file(SHA256 "${WORK}/song.mgproj" _after)
ps_check("the song changed" _before STREQUAL _after)

# A score file has no song beside it; a file that is neither is refused.
execute_process(COMMAND "${CLI}" export song.mgproj --dir . --name made --no-audio WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_QUIET)
ps_check("the score was not made" _rc EQUAL 0)
check(0 made/score.musicxml)
ps_check("the line of a score file is wrong: ${_out}" _out MATCHES "^score notation=0 not_read=0\n")
# MG-1603: every command that takes a MIDI file as its song takes a score, with either ending. 
file(COPY_FILE "${WORK}/made/score.musicxml" "${WORK}/made.xml")
foreach(_score made/score.musicxml made.xml)
    get_filename_component(_end "${_score}" LAST_EXT)
    foreach(_command "analyze;${_score}" "validate;${_score}" "adherence;${_score};--prompt;a calm song" "render;${_score};--out;r${_end}.wav"
                     "lanes;export;${_score};--layout;industrial-26;--out;l${_end}.mid"
                     "lanes;album;${_score};--layout;industrial-26;--dir;a${_end}"
                     "export;${_score};--dir;e${_end};--name;s;--no-audio" "midi-export;${_score};--dir;m${_end};--name;s")
        execute_process(COMMAND "${CLI}" ${_command} WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
        ps_check("${_command}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
    endforeach()
endforeach()
foreach(_end .musicxml .xml)
    file(GLOB _songs "${WORK}/a${_end}/*.mid")
    ps_check("lanes album wrote no file of a score" _songs)
endforeach()
# A mistake in a score is named with its bar, part and kind.
file(READ "${WORK}/made/score.musicxml" _xml)
string(REPLACE "</duration>" "</duration><tie type=\"start\"/>" _xml "${_xml}")
file(WRITE "${WORK}/untied.musicxml" "${_xml}")
check(0 untied.musicxml)
ps_check("the broken ties are not listed: ${_out}" _out MATCHES "notation bar 1, part 1 \"Pad\": [^\n]*tie")
check(3 missing.mgproj)
file(WRITE "${WORK}/text.mid" "no music")
check(4 text.mid)
message("score_check: OK")
