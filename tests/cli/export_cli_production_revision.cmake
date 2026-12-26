# MG-1786 backlog.cap_0299.ac02_cli_production_midi_equals_studio: the headless production export of an older revision
# (`midigenesis_ws studio export --project W --revision R1 --format production`) and the studio window's production export
# of the same revision (the shared default of MainWindow::exportProductionMidiTo, run by export_guard_check window_production
# on that revision's project) write the same files with the same bytes, and the song file starts with the tempo map track.
# The test-only planted fault production-drop-conductor (removing that track from the window's copy) must be caught.
# cmake -DWS=<midigenesis_ws> -DTOOL=<mg_core_tests> -DORACLE=<mg_oracle_smf> -DWORK=<dir> -P export_cli_production_revision.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST export_cli_production_revision)
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
# Two revisions on main: the first song, then a second one read in again from a MIDI file of other notes.
ps_track(_lead 10 Lead lead 0 80 false "[1,0,960,60,90,0,false,\"\"],[2,480,960,60,90,0,false,\"\"],[3,1440,480,64,90,0,false,\"\"]" "")
ps_track(_bass 11 Bass bass 1 33 false "[4,0,1920,36,80,0,false,\"\"]" "")
ps_project("${WORK}/one.mgproj" 2 "" "${_lead},${_bass}")
ps_track(_lead2 10 Lead lead 0 80 false "[1,0,480,67,90,0,false,\"\"]" "")
ps_project("${WORK}/two.mgproj" 2 "" "${_lead2},${_bass}")
macro(run what)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 300)
    ps_check("${what}: exit ${_rc}: ${_out}${_err}" _rc EQUAL 0)
endmacro()
run("import" "${WS}" import "${WORK}/one.mgproj" --into "${WORK}/ws" --json)
execute_process(COMMAND "${TOOL}" export_guard_check window_production "${WORK}/two.mgproj" "${WORK}" two RESULT_VARIABLE _rc)
ps_check("the second song's files" _rc EQUAL 0)
run("reimport" "${WS}" reimport "${WORK}/ws" "${WORK}/two/two.mid" --json)
run("history" "${WS}" history "${WORK}/ws" --json)
string(JSON _n LENGTH "${_out}" revisions)
# Newest first: the reimport (the head), the first song, and the empty start of the folder.
ps_check("main has ${_n} revisions, want 3: ${_out}" _n EQUAL 3)
string(JSON _head_reason GET "${_out}" revisions 0 reason)
ps_check("the newest revision is not the reimport: ${_out}" _head_reason STREQUAL "import midi two.mid")
# The older revision: the first song, the one before the head.
string(JSON _r1 GET "${_out}" revisions 1 id)
string(JSON _author GET "${_out}" revisions 1 author)
ps_check("the revision before the head is the first song: ${_out}" _author STREQUAL "user")
ps_check("no older revision in: ${_out}" _r1)

file(MAKE_DIRECTORY "${WORK}/A")  # the export makes A/song and refuses a missing parent
run("headless production export of R1" "${WS}" studio export --project "${WORK}/ws" --revision "${_r1}" --format production --out "${WORK}/A" --json)
run("R1 as a project" "${WS}" export "${WORK}/ws" --revision "${_r1}" --format mgproj --out "${WORK}/r1.mgproj")
file(MAKE_DIRECTORY "${WORK}/B" "${WORK}/P")
run("the window's production export of R1" "${TOOL}" export_guard_check window_production "${WORK}/r1.mgproj" "${WORK}/B" song)
run("the planted fault" "${TOOL}" export_guard_check window_production "${WORK}/r1.mgproj" "${WORK}/P" song production-drop-conductor)

ps_tree(_a "${WORK}/A/song")
ps_tree(_b "${WORK}/B/song")
ps_tree(_p "${WORK}/P/song")
ps_check("the headless export wrote nothing" _a)
string(JOIN "|" _a ${_a})
string(JOIN "|" _b ${_b})
string(JOIN "|" _p ${_p})
ps_check("the two routes differ:\n headless ${_a}\n window   ${_b}" "${_a}" STREQUAL "${_b}")
ps_check("the planted fault production-drop-conductor was not caught" NOT "${_a}" STREQUAL "${_p}")
# The older revision was exported, not the head: its lead has three notes, the head's one.
ps_events(_events "${ORACLE}" "${WORK}/A/song/song.mid")
list(FILTER _events INCLUDE REGEX "kind=note_on")
list(LENGTH _events _notes)
ps_check("the export has ${_notes} notes, want 4 (revision R1)" _notes EQUAL 4)
# The tempo map track comes first in the song file.
ps_events(_events "${ORACLE}" "${WORK}/A/song/song.mid")
list(FILTER _events INCLUDE REGEX "^t=0 .*kind=meta type=81")
ps_check("the song file has no tempo in its first track" _events)
message(STATUS "export_cli_production_revision: OK")
