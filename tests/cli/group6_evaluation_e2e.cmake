# Group 6 (evaluation) end-to-end test on a person's way, through the released binaries (cmake -P, offline, nothing paid):
# one MGL song is written, compiled to MIDI and read back by the commands a person runs:
#   1 midigenesis analyze song.mid             the playing report gives note, pedal-sustained and arrangement time apart (MG-3378)
#   2 studio theory check --report             every finding names its rule, its convention and its notes (MG-2994)
#   3 studio melody recurrence recall          each place exact or transformed, counts add up (MG-3047)
#   4 studio metrics batch --lead-lane-from --coverage
#                                              lead-lookup states in the summary (MG-3044), a coverage file whose counts add up
#                                              to the rows (MG-2998); STORED: the table and the coverage file; a second run
#                                              without --overwrite is refused (exit 7) and leaves both files byte-identical
#   5 KILL: a long batch killed while it scores leaves each file absent or complete and the earlier files unchanged;
#     the restart refuses (exit 7) or writes what an uninterrupted run writes
#   6 studio smf diff --what layers            two compiled songs that differ in one note, and a copy: the heard change with its bar
#                                              and beat, and `identical` with the list of what was not compared (MG-3335)
#   7 studio theory check --report             a planted song in parallel fifths: the finding with its rule and its notes; a cadence
#                                              entry names its kind and its reading (MG-2994)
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

# 5 KILL and restart (decision 446, rule 2d): a long batch is really killed (execute_process TIMEOUT ends the process)
#   while it scores; afterwards the table and the coverage file are each absent or complete (atomic writes, no temporary
#   file left), the earlier stored files keep their bytes, and the restart without --overwrite either refuses (exit 7,
#   nothing written again) or writes files equal to an uninterrupted run of the same list.
file(SHA256 "${WORK}/t.tsv" _keep_t)
file(SHA256 "${WORK}/cov.tsv" _keep_c)
set(_killed 0)
# The list names each song once, so the long batch scores copies of the song.
file(MAKE_DIRECTORY "${WORK}/many")
set(_copies 0)
foreach(_n 1000 4000)
    set(_lines "")
    foreach(_i RANGE 1 ${_n})
        if(_i GREATER _copies)
            file(COPY_FILE "${WORK}/song.mid" "${WORK}/many/s${_i}.mid")
        endif()
        string(APPEND _lines "many/s${_i}.mid\n")
    endforeach()
    set(_copies ${_n})
    file(WRITE "${WORK}/long.tsv" "${_lines}")
    file(REMOVE "${WORK}/k.tsv" "${WORK}/kcov.tsv")
    execute_process(COMMAND "${WS}" studio metrics batch --list long.tsv --all --out k.tsv --coverage kcov.tsv --json
                    WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE _ko ERROR_VARIABLE _ke RESULT_VARIABLE _krc TIMEOUT 1)
    if(NOT _krc MATCHES "^[0-9]+$")  # "Process terminated due to timeout": the program was killed
        set(_killed ${_n})
        break()
    endif()
endforeach()
if(NOT _killed)
    fail("kill: no batch ran long enough to be killed (last exit ${_krc})")
else()
    message(STATUS "kill: the batch of ${_killed} songs was killed (${_krc})")
    file(GLOB _left "${WORK}/*.tmp*" "${WORK}/.*tmp*" "${WORK}/*~")
    if(_left)
        fail("kill: temporary files left behind: ${_left}")
    endif()
    # Uninterrupted reference run of the same list.
    execute_process(COMMAND "${WS}" studio metrics batch --list long.tsv --all --out ref.tsv --coverage refcov.tsv --json
                    WORKING_DIRECTORY "${WORK}" OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rrc TIMEOUT 300)
    set(_had_table 0)
    foreach(_f k.tsv kcov.tsv)
        if(EXISTS "${WORK}/${_f}")
            set(_had_table 1)
        endif()
    endforeach()
    foreach(_pair "k.tsv;ref.tsv" "kcov.tsv;refcov.tsv")
        list(GET _pair 0 _a)
        list(GET _pair 1 _b)
        if(EXISTS "${WORK}/${_a}")
            file(SHA256 "${WORK}/${_a}" _ha)
            file(SHA256 "${WORK}/${_b}" _hb)
            if(NOT _ha STREQUAL _hb)
                fail("kill: ${_a} was left half written")
            endif()
        endif()
    endforeach()
    # Restart.
    execute_process(COMMAND "${WS}" studio metrics batch --list long.tsv --all --out k.tsv --coverage kcov.tsv --json
                    WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE _so ERROR_QUIET RESULT_VARIABLE _src TIMEOUT 300)
    if(_had_table)
        if(NOT _src EQUAL 7)
            fail("restart onto files the killed run left: exit ${_src} (want 7, nothing written twice)")
        endif()
    elseif(NOT _src EQUAL 0)
        fail("restart after the kill: exit ${_src}: ${_so}")
    endif()
    foreach(_pair "k.tsv;ref.tsv" "kcov.tsv;refcov.tsv")
        list(GET _pair 0 _a)
        list(GET _pair 1 _b)
        if(NOT EXISTS "${WORK}/${_a}")
            fail("restart: ${_a} missing")
        else()
            file(SHA256 "${WORK}/${_a}" _ha)
            file(SHA256 "${WORK}/${_b}" _hb)
            if(NOT _ha STREQUAL _hb)
                fail("restart: ${_a} differs from an uninterrupted run")
            endif()
        endif()
    endforeach()
    file(SHA256 "${WORK}/t.tsv" _now_t)
    file(SHA256 "${WORK}/cov.tsv" _now_c)
    if(NOT _now_t STREQUAL _keep_t OR NOT _now_c STREQUAL _keep_c)
        fail("kill: the earlier stored table or coverage file changed")
    endif()
endif()

# 6 MG-3335 and 7 MG-2994: two songs that a person could write. In `fifths` both voices move in step a twelfth apart.
foreach(_name fifths other)
    set(_top "G4 A4 B4 C5")
    if(_name STREQUAL "other")
        set(_top "G4 A4 B4 D5")
    endif()
    file(WRITE "${WORK}/${_name}.mgl" "MGL 1
COMPOSITION \"Fifths\"
KEY C_MAJOR
TEMPO 100
SECTION A 2 BARS
HARMONY main { C | C }
THEME TOP { MOTIF ${_top}; RHYTHM 1/4 1/4 1/4 1/4 }
THEME LOW { MOTIF C3 D3 E3 F3; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME TOP }
TRACK BASS { ROLE BASS; THEME LOW }
")
    run(_o _rc "${ANALYZE}" mgl compile "${WORK}/${_name}.mgl" --out "${WORK}/${_name}.mid")
    if(NOT _rc EQUAL 0)
        fail("compile ${_name}: exit ${_rc}: ${_o}")
    endif()
endforeach()
run(_o _rc "${WS}" studio smf diff --a "${WORK}/fifths.mid" --b "${WORK}/other.mid" --what layers --json)
string(JSON _lo ERROR_VARIABLE _e GET "${_o}" result layers layer_outcome)
string(JSON _n ERROR_VARIABLE _e GET "${_o}" result layers layers notes count)
string(JSON _bar ERROR_VARIABLE _e GET "${_o}" result layers layers notes changes 0 bar)
string(JSON _beat ERROR_VARIABLE _e GET "${_o}" result layers layers notes changes 0 beat)
if(NOT _lo STREQUAL "sounding" OR NOT _n GREATER 0 OR NOT _bar EQUAL 1 OR NOT _beat EQUAL 4)
    fail("smf diff of two songs: exit ${_rc}, ${_lo}, ${_n} note changes, the first at bar ${_bar} beat ${_beat} (want sounding, bar 1 beat 4): ${_o}")
endif()
file(COPY_FILE "${WORK}/fifths.mid" "${WORK}/fifths-copy.mid")
run(_o _rc "${WS}" studio smf diff --a "${WORK}/fifths.mid" --b "${WORK}/fifths-copy.mid" --what layers --json)
string(JSON _lo ERROR_VARIABLE _e GET "${_o}" result layers layer_outcome)
string(JSON _nc ERROR_VARIABLE _e GET "${_o}" result layers not_compared)
if(NOT _rc EQUAL 0 OR NOT _lo STREQUAL "identical" OR NOT _nc MATCHES "note_off_order")
    fail("smf diff of a copy: exit ${_rc}, ${_lo}, not compared: ${_nc}")
endif()
run(_o _rc "${WS}" studio theory check --input "${WORK}/fifths.mgl" --report --json)
string(JSON _n ERROR_VARIABLE _e LENGTH "${_o}" result report entries)
set(_fifths 0)
if(_n GREATER 0)
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _rule GET "${_o}" result report entries ${_i} rule_id)
        if(_rule STREQUAL "vl.parallel_fifths")
            string(JSON _title GET "${_o}" result report entries ${_i} convention title)
            string(JSON _bar GET "${_o}" result report entries ${_i} located_notes 0 bar)
            if(_bar GREATER 0 AND _title STREQUAL "parallel fifths")
                math(EXPR _fifths "${_fifths} + 1")
            endif()
        endif()
    endforeach()
endif()
if(NOT _fifths EQUAL 7)  # eight notes a fifth (and octaves) apart move together: seven steps
    fail("theory check of the planted song: ${_fifths} parallel fifths (want 7): ${_o}")
endif()
file(WRITE "${WORK}/cadence.mgl" "MGL 1
KEY C_MAJOR
TEMPO 100
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME TOP { MOTIF E4 F4 D4 C4; RHYTHM 1/1 1/1 1/1 1/1 }
THEME LOW { MOTIF C3 F2 G2 C3; RHYTHM 1/1 1/1 1/1 1/1 }
TRACK LEAD { ROLE LEAD; THEME TOP }
TRACK BASS { ROLE BASS; THEME LOW }
")
run(_o _rc "${WS}" studio theory check --input "${WORK}/cadence.mgl" --report --json)
set(_got "")
foreach(_key rule_id kind reading)
    string(JSON _v ERROR_VARIABLE _e GET "${_o}" result report entries 0 ${_key})
    list(APPEND _got "${_v}")
endforeach()
string(JSON _n ERROR_VARIABLE _e LENGTH "${_o}" result report entries)
if(NOT "${_got}" STREQUAL "cad.type;PAC;chord_map" OR NOT _n EQUAL 1)
    fail("theory check of a song that ends G, C: ${_n} findings, the first [${_got}] (want one: cad.type;PAC;chord_map): ${_o}")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "group6_evaluation_e2e: ${_failures} failures")
endif()
message(STATUS "group6_evaluation_e2e: OK")
