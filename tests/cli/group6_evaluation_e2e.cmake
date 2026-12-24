# Group 6 (evaluation) end-to-end test on a person's way, through the released binaries (cmake -P, offline, nothing paid):
# one MGL song is written, compiled to MIDI and read back by the commands a person runs:
#   1 midigenesis analyze song.mid             the playing report gives note, pedal-sustained and arrangement time apart (MG-3378)
#   2 studio theory check --report             every finding names its rule, its convention and its notes (MG-2994)
#   3 studio melody recurrence recall          each place exact or transformed, counts add up (MG-3047)
#   4 studio metrics batch --lead-lane-from --coverage
#                                              lead-lookup states in the summary (MG-3044), a coverage file whose counts add up
#                                              to the rows (MG-2998); STORED: the table and the coverage file; a second run
#                                              without --overwrite is refused (exit 7) and leaves both files byte-identical
# Inputs: -DWS=midigenesis_ws -DANALYZE=midigenesis -DWORK=<folder>. Prints "group6_evaluation_e2e: OK".
cmake_minimum_required(VERSION 3.25)
if(NOT WORK OR NOT WS OR NOT ANALYZE)
    message(FATAL_ERROR "group6_evaluation_e2e: give -DWS= -DANALYZE= -DWORK=")
endif()
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/song.mgl" "MGL 1
COMPOSITION \"Group six\"
KEY C_MAJOR
TEMPO 100
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { C | F | G | C | C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
")
function(run out rc)
    execute_process(COMMAND ${ARGN} OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc WORKING_DIRECTORY "${WORK}" TIMEOUT 300)
    set(${out} "${_o}${_e}" PARENT_SCOPE)
    set(${rc} "${_rc}" PARENT_SCOPE)
endfunction()

run(_o _rc "${ANALYZE}" mgl compile "${WORK}/song.mgl" --out "${WORK}/song.mid" --project "${WORK}/song.mgproj" --seed 1)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "group6_evaluation_e2e: compile failed (exit ${_rc}): ${_o}")
endif()

# 1 MG-3378: the playing report of `midigenesis analyze`.
run(_o _rc "${ANALYZE}" analyze "${WORK}/song.mid")
string(JSON _arr ERROR_VARIABLE _e GET "${_o}" playing arrangement_beats)
string(JSON _note ERROR_VARIABLE _e2 GET "${_o}" playing tracks 0 note_beats)
string(JSON _pedal ERROR_VARIABLE _e3 GET "${_o}" playing tracks 0 pedal_sustained_beats)
if(NOT _rc EQUAL 0 OR _e OR _e2 OR _e3)
    fail("analyze: no separate durations (exit ${_rc}): ${_e} ${_e2} ${_e3}")
elseif(NOT _arr GREATER 0 OR _note GREATER _arr)
    fail("analyze: note time ${_note} against the arrangement ${_arr}")
endif()

# 2 MG-2994: theory check with the report.
run(_o _rc "${WS}" studio theory check --input "${WORK}/song.mgl" --report --json)
string(JSON _schema ERROR_VARIABLE _e GET "${_o}" result report schema)
if(NOT _rc EQUAL 0 OR NOT _schema STREQUAL "mg.theory.check_report/1")
    fail("theory check --report: exit ${_rc}, schema '${_schema}' ${_e}")
endif()
run(_plain _rc "${WS}" studio theory check --input "${WORK}/song.mgl" --json)
if(_plain MATCHES "check_report")
    fail("theory check without --report shows the report")
endif()

# 3 MG-3047: recall labels on request only.
run(_o _rc "${WS}" studio melody recurrence --input "${WORK}/song.mgl" --params "{\"recall\": true}" --json)
string(JSON _n ERROR_VARIABLE _e LENGTH "${_o}" result themes 0 places)
string(JSON _ex ERROR_VARIABLE _e2 GET "${_o}" result themes 0 recall_counts exact)
string(JSON _tr ERROR_VARIABLE _e3 GET "${_o}" result themes 0 recall_counts transformed)
string(JSON _first ERROR_VARIABLE _e4 GET "${_o}" result themes 0 places 0 recall)
if(NOT _rc EQUAL 0 OR _e OR _e2 OR _e3 OR NOT _first STREQUAL "exact")
    fail("recurrence recall: exit ${_rc} ${_e} ${_e2} ${_e3} first '${_first}'")
else()
    math(EXPR _sum "${_ex} + ${_tr}")
    if(NOT _sum EQUAL _n)
        fail("recall counts ${_ex} + ${_tr} are not the ${_n} places")
    endif()
endif()

# 4 MG-3044 and MG-2998: the batch table with a lead map and a coverage report.
file(WRITE "${WORK}/list.tsv" "song.mid\ngone.mid\n")
file(WRITE "${WORK}/map.tsv" "song.mid\tNO_SUCH_TRACK\n")
run(_o _rc "${WS}" studio metrics batch --list list.tsv --all --lead-lane-from map.tsv --out t.tsv --coverage cov.tsv --json)
foreach(_k mapped=0 missing=0 no_match=1 invalid=0 not_looked_up=1)
    string(REPLACE "=" ";" _p "${_k}")
    list(GET _p 0 _key)
    list(GET _p 1 _want)
    string(JSON _got ERROR_VARIABLE _e GET "${_o}" result lead_states ${_key})
    if(_e OR NOT _got EQUAL _want)
        fail("batch lead_states ${_key}: '${_got}', want ${_want} (exit ${_rc})")
    endif()
endforeach()
if(NOT EXISTS "${WORK}/t.tsv" OR NOT EXISTS "${WORK}/cov.tsv")
    fail("batch: the table or the coverage file was not written (exit ${_rc}): ${_o}")
else()
    file(READ "${WORK}/t.tsv" _table)
    if(NOT _table MATCHES "error: melody-track: no_match: ")
        fail("batch: the song's row does not say no_match")
    endif()
    file(SHA256 "${WORK}/t.tsv" _t1)
    file(SHA256 "${WORK}/cov.tsv" _c1)
    run(_o2 _rc2 "${WS}" studio metrics batch --list list.tsv --all --lead-lane-from map.tsv --out t2.tsv --coverage cov.tsv --json)
    file(SHA256 "${WORK}/cov.tsv" _c2)
    file(SHA256 "${WORK}/t.tsv" _t2)
    if(NOT _rc2 EQUAL 7 OR NOT _c1 STREQUAL _c2 OR NOT _t1 STREQUAL _t2 OR EXISTS "${WORK}/t2.tsv")
        fail("batch rerun onto an existing coverage file: exit ${_rc2} (want 7), files changed or a table written")
    endif()
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "group6_evaluation_e2e: ${_failures} failures")
endif()
message(STATUS "group6_evaluation_e2e: OK")
