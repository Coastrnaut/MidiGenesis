# MG-1517 backlog.cap_0172.ac01_studio_export_production_midi: the studio's guided export, with the production items
# chosen (song file, track files, stem metadata), writes the same files and the same report as `midigenesis midi-export`
# for the same song and name. Also carried MG-1786 AC-2: file for file, tempo map (conductor) track first.
# cmake -DTOOL=<mg_core_tests> -DCLI=<midigenesis> -DORACLE=<mg_oracle_smf> -DWORK=<dir> -P export_studio_production.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST export_studio_production)
include("${CMAKE_CURRENT_LIST_DIR}/../cmake/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/studio" "${WORK}/cli")
# Two notes of key 60 overlap on the lead, so the MIDI writer rewrites one of them and the report is not empty.
ps_track(_lead 10 Lead lead 0 80 false "[1,0,960,60,90,0,false,\"\"],[2,480,960,60,90,0,false,\"\"],[3,1440,480,64,90,0,false,\"\"]" "")
ps_track(_bass 11 Bass bass 1 33 false "[4,0,1920,36,80,0,false,\"\"]" "")
ps_project("${WORK}/song.mgproj" 2 "" "${_lead},${_bass}")

execute_process(COMMAND "${TOOL}" export_guard_check studio_production "${WORK}/song.mgproj" "${WORK}/studio" song
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _studio ERROR_VARIABLE _err TIMEOUT 300)
ps_check("the studio export failed (${_rc}): ${_studio}${_err}" _rc EQUAL 0)
execute_process(COMMAND "${CLI}" midi-export "${WORK}/song.mgproj" --dir "${WORK}/cli" --name song
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _cli TIMEOUT 300)
ps_check("midi-export failed (${_rc}): ${_out}${_cli}" _rc EQUAL 0)

# Same files, same bytes.
ps_tree(_a "${WORK}/studio/song")
ps_tree(_b "${WORK}/cli/song")
ps_check("the studio export wrote nothing" _a)
string(JOIN "|" _a ${_a})
string(JOIN "|" _b ${_b})
ps_check("the folders differ:\n studio ${_a}\n cli    ${_b}" "${_a}" STREQUAL "${_b}")
foreach(_plain full_composition.mid composition.json score.musicxml export_report.json)
    ps_check("the studio export wrote the plain bundle file ${_plain}" NOT EXISTS "${WORK}/studio/song/${_plain}")
endforeach()
ps_check("song.mid is missing" EXISTS "${WORK}/studio/song/song.mid")

# The conductor (tempo map) track comes first in the song file.
ps_events(_events "${ORACLE}" "${WORK}/studio/song/song.mid")
list(FILTER _events INCLUDE REGEX "^t=0 .*kind=meta type=81")
ps_check("the song file has no tempo in its first track" _events)

# Same report lines, same order, at least one.
string(REPLACE "\r" "" _studio "${_studio}")
string(REPLACE "\r" "" _cli "${_cli}")
string(REGEX MATCH "REPORT-BEGIN\n(.*)REPORT-END" _ "${_studio}")
set(_studio_lines "${CMAKE_MATCH_1}")
string(REGEX MATCHALL "[^\n]+" _sl "${_studio_lines}")
string(REGEX MATCHALL "[^\n]+" _cl "${_cli}")
list(FILTER _cl INCLUDE REGEX "^(export_report|midi_rewritten|midi_key_approximated|export_drop):")
ps_check("the report is empty, so the comparison proves nothing: ${_cli}" _sl)
string(JOIN "|" _sl ${_sl})
string(JOIN "|" _cl ${_cl})
ps_check("the report lines differ:\n studio ${_sl}\n cli    ${_cl}" "${_sl}" STREQUAL "${_cl}")
message(STATUS "export_studio_production: OK")
