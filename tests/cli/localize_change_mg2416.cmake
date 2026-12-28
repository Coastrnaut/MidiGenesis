# MG-2416 user path: two versions of a plan compiled by the real `midigenesis mgl compile` (the second adds a dissonant
# cluster C#5 D5 F#5 G#5 in bar 6 on the BELL part), then `metric_tool localize-change` (the test tool route the spec
# names) prints where the change landed: bar index 5 (0-based, as MG-272 numbers bars) is the only changed bar, four notes
# were added there, it is ranked first for harmony.dissonance_rate and forms one region; an unknown metric is refused
# with localization.unknown_metric and an audio metric with localization.unsupported_family. Then `metric_tool
# motif-search`: for the stored plan of tests/fixtures/mg2416 the report equals the one stored before MG-2416, byte for
# byte; with --limits it is the same report plus how far the search looked (8 voices from the top and the bottom, 4 of the
# 20 chord pitches skipped). Nothing is written: both projects keep their bytes. Inputs: -DEXE -DTOOL -DFIX -DWORK.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
function(fail what)
    message(FATAL_ERROR "cli.localize_change_mg2416: ${what}")
endfunction()
set(_plan "MGL 1
COMPOSITION \"MG-2416 change localization\"
PPQ 96
TEMPO 100
KEY C_MAJOR
METER 4/4
SECTION Verse 8 BARS
HARMONY { C | F | G | C | C | F | G | C }
THEME hook { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK MEL { ROLE lead; THEME hook }
TRACK BELL { ROLE pad }
PATCH TRACK BELL BARS 2..2 { NOTE E5 AT BAR 2 LENGTH 1/2 }
")
file(WRITE "${WORK}/before.mgl" "${_plan}")
file(WRITE "${WORK}/after.mgl" "${_plan}PATCH TRACK BELL BARS 6..6 { NOTE C#5 AT BAR 6 LENGTH 1/2 }
PATCH TRACK BELL BARS 6..6 { NOTE D5 AT BAR 6 LENGTH 1/2 }
PATCH TRACK BELL BARS 6..6 { NOTE F#5 AT BAR 6 LENGTH 1/2 }
PATCH TRACK BELL BARS 6..6 { NOTE G#5 AT BAR 6 LENGTH 1/2 }
")
foreach(v before after)
    execute_process(COMMAND "${EXE}" mgl compile "${WORK}/${v}.mgl" --out "${WORK}/${v}.mid" --project "${WORK}/${v}.mgproj" --seed 1
                    RESULT_VARIABLE rc OUTPUT_VARIABLE ignored ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        fail("mgl compile ${v} failed (${rc}): ${err}")
    endif()
    file(SHA256 "${WORK}/${v}.mgproj" _sha_${v})
endforeach()
execute_process(COMMAND ${TOOL} localize-change "${WORK}/before.mgproj" "${WORK}/after.mgproj" harmony.dissonance_rate
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    fail("localize-change failed (${rc}): ${err}")
endif()
string(JSON _changed GET "${out}" changedBars)
string(REGEX REPLACE "[ \n\r\t]" "" _changed "${_changed}")
if(NOT _changed STREQUAL "[5]")
    fail("changedBars is ${_changed}, not [5]: ${out}")
endif()
string(JSON _first GET "${out}" ranked 0)
string(JSON _regions LENGTH "${out}" regions)
string(JSON _rstart GET "${out}" regions 0 startBar)
string(JSON _rend GET "${out}" regions 0 endBar)
if(NOT _first EQUAL 5 OR NOT _regions EQUAL 1 OR NOT _rstart EQUAL 5 OR NOT _rend EQUAL 6)
    fail("ranked first ${_first}, ${_regions} region(s) [${_rstart},${_rend}): ${out}")
endif()
string(JSON _nbars LENGTH "${out}" bars)
math(EXPR _last "${_nbars} - 1")
set(_added "")
foreach(i RANGE ${_last})
    string(JSON _b GET "${out}" bars ${i} bar)
    if(_b EQUAL 5)
        string(JSON _added GET "${out}" bars ${i} added)
    endif()
endforeach()
if(NOT _added EQUAL 4)
    fail("bar 5 added ${_added} notes, not 4")
endif()
execute_process(COMMAND ${TOOL} localize-change "${WORK}/before.mgproj" "${WORK}/after.mgproj" no.such_metric
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 0 OR NOT err MATCHES "localization.unknown_metric")
    fail("an unknown metric gave exit ${rc}: ${err}")
endif()
execute_process(COMMAND ${TOOL} localize-change "${WORK}/before.mgproj" "${WORK}/after.mgproj" audio.rms_dbfs
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 0 OR NOT err MATCHES "localization.unsupported_family")
    fail("an audio metric gave exit ${rc}: ${err}")
endif()

execute_process(COMMAND "${EXE}" mgl compile "${FIX}/motif-plan.mgl" --out "${WORK}/motif.mid" --project "${WORK}/motif.mgproj" --seed 1
                RESULT_VARIABLE rc OUTPUT_VARIABLE ignored ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    fail("mgl compile of the stored plan failed (${rc}): ${err}")
endif()
file(SHA256 "${WORK}/motif.mgproj" _sha_motif)
execute_process(COMMAND ${TOOL} motif-search "${WORK}/motif.mgproj" MEL 1 1 OUTPUT_FILE "${WORK}/plain.json" RESULT_VARIABLE rc ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    fail("motif-search failed (${rc}): ${err}")
endif()
file(STRINGS "${FIX}/motif-report-mg687.json" _stored)
file(STRINGS "${WORK}/plain.json" _plain)
if(NOT _plain STREQUAL _stored)
    fail("the motif report differs from the one stored before MG-2416")
endif()
execute_process(COMMAND ${TOOL} motif-search "${WORK}/motif.mgproj" MEL 1 1 --limits RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    fail("motif-search --limits failed (${rc}): ${err}")
endif()
string(JSON _rank GET "${out}" limits voiceRankLimit)
string(JSON _reached GET "${out}" limits limitReached)
string(JSON _track GET "${out}" limits skippedRanks 1 trackIndex)
string(JSON _skipped GET "${out}" limits skippedRanks 1 skipped)
if(NOT _rank EQUAL 8 OR NOT _reached OR NOT _track EQUAL 1 OR NOT _skipped EQUAL 4)
    fail("limits: rank ${_rank}, reached ${_reached}, track ${_track} skipped ${_skipped}")
endif()
string(JSON _rest REMOVE "${out}" limits)
file(READ "${FIX}/motif-report-mg687.json" _storedText)
string(JSON _same EQUAL "${_rest}" "${_storedText}")
if(NOT _same)
    fail("--limits changed more than the limits block")
endif()

foreach(v before after motif)
    file(SHA256 "${WORK}/${v}.mgproj" _now)
    if(NOT _now STREQUAL _sha_${v})
        fail("${v}.mgproj changed")
    endif()
endforeach()
message(STATUS "cli.localize_change_mg2416: OK")
