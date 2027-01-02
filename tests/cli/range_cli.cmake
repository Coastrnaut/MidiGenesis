# MG-3706 cli.range: the range guard on every CLI optimisation path and the `studio range` exit codes (synthetic inputs).
#  - owner decisions 243/244: `midigenesis suggest` (single, --batch, --score-batch) refuses a range profile with
#    "Range profiles unsupported" (exit 5); `studio chart headroom --weights range-rnb` refuses with range.not_gated (7);
#  - studio range variants: no --seeds and C10 without --genre-median are usage errors (2); an unreadable list is
#    studio.io.range (3); an empty list is studio.validation.list (5); an existing variants.tsv without --overwrite is
#    studio.output.exists (7); a list naming a missing file writes variants.tsv with failed rows (0);
#  - studio range build and screen without inputs are usage errors (2); build on unreadable inputs is studio.io.range (3).
# Inputs: -DCORE= (midigenesis_studio_core) -DCLI= (midigenesis) -DCHART= (the funk fixture chart) -DWORK=
cmake_minimum_required(VERSION 3.25)
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/out")
set(ENV{QT_QPA_PLATFORM} offscreen)
include("${CMAKE_CURRENT_LIST_DIR}/folder_state.cmake")
function(studio want_rc want_text)
    execute_process(COMMAND "${CORE}" studio ${ARGN} --json OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL want_rc OR NOT "${_out}${_err}" MATCHES "${want_text}")
        message(STATUS "FAIL: exit ${_rc}, want ${want_rc} and '${want_text}': ${ARGN}\n${_out}\n${_err}")
        set(_failures 1 PARENT_SCOPE)
    endif()
endfunction()
function(suggest)
    execute_process(COMMAND "${CLI}" suggest ${ARGN} --json OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 5 OR NOT _err MATCHES "Range profiles unsupported")
        message(STATUS "FAIL: suggest ${ARGN}: exit ${_rc} ${_err}")
        set(_failures 1 PARENT_SCOPE)
    endif()
endfunction()

file(COPY_FILE "${CHART}" "${WORK}/song.mgchart")
suggest("${WORK}/song.mgchart" --dialect funk --weights range-rnb --lead LEAD --reference-midi "${WORK}/none.mid")
file(WRITE "${WORK}/batch.txt" "song.mgchart\n")
suggest(--batch "${WORK}/batch.txt" --out "${WORK}/batch.json" --dialect funk --weights range-rnb)
file(WRITE "${WORK}/score.json" "{\"schema\": \"mg.suggest.score_batch.input/1\", \"dialect\": \"funk\", \"weights\": \"range-electronic\", \"lead\": \"LEAD\"}\n")
suggest(--score-batch "${WORK}/score.json" --out "${WORK}/score-out.json")
studio(7 "range.not_gated" chart headroom "${WORK}/song.mgchart" --original "${WORK}/song.mgchart" --dialect funk --weights range-rnb)
# FR-024: the reporting-only path accepts --profile range-<genre> by name; no profile is built on this branch, so it
# reports the unknown profile (not a gate refusal), and a non-range --profile is a validation error.
studio(3 "score.unknown_profile" chart analyze "${WORK}/song.mgchart" --dialect funk --profile range-rnb)
studio(3 "chart.analysis.profile" chart analyze "${WORK}/song.mgchart" --dialect funk --profile funk)

# MG-3707 studio range gate: usage (no profile; a missing set) and an unreadable profile.
studio(2 "studio.usage" range gate --date 2026-12-20 --out "${WORK}/gate.json")
studio(2 "studio.usage.range" range gate --profile-file "${WORK}/p.json" --set funk200=a,b --date 2026-12-20 --out "${WORK}/gate.json")
studio(3 "studio.io.range" range gate --profile-file "${WORK}/nothing.json" --set funk200=a,b --set industrial96=a,b --set lakh0=a,b --date 2026-12-20 --out "${WORK}/gate.json")

# MG-4917: --coverage is a file that the gate reads, also when --out has the same text.
file(WRITE "${WORK}/coverage.json" "{\"mine\": true}")
studio(2 "studio.usage.output_is_input" range gate --profile-file "${WORK}/p.json" --set funk200=a,b --set industrial96=a,b --set lakh0=a,b --coverage "${WORK}/coverage.json" --date 2026-12-20 --out "${WORK}/coverage.json" --overwrite)
file(READ "${WORK}/coverage.json" _coverage)
if(NOT _coverage STREQUAL "{\"mine\": true}")
    message(STATUS "FAIL: range gate replaced its --coverage file")
    set(_failures 1)
endif()

file(WRITE "${WORK}/list.txt" "# planted\nmissing.mid\n")
file(WRITE "${WORK}/empty.txt" "# nothing\n")
studio(2 "studio.usage" range variants --list "${WORK}/list.txt" --out "${WORK}/out")
studio(2 "studio.usage.range" range variants --list "${WORK}/list.txt" --seeds 1 --ops C10 --out "${WORK}/out")
studio(3 "studio.io.range" range variants --list "${WORK}/nolist.txt" --seeds 1 --genre-median 60 --out "${WORK}/out")
studio(5 "studio.validation.list" range variants --list "${WORK}/empty.txt" --seeds 1 --genre-median 60 --out "${WORK}/out")
# MG-5008: the practice run writes no variant and no table, also with a readable song.
file(COPY_FILE "${MIDI}" "${WORK}/song.mid")
file(WRITE "${WORK}/one.txt" "song.mid\n")
folder_state(_before "${WORK}")
studio(0 "\"written\": ?0" range variants --list "${WORK}/one.txt" --seeds 1,2 --ops C0,C1 --out "${WORK}/out" --dry-run)
folder_state(_after "${WORK}")
if(NOT _after STREQUAL _before)
    fail("range variants --dry-run changed the folder:\n${_after}")
endif()
studio(0 "mg.range_variants/1" range variants --list "${WORK}/list.txt" --seeds 1,2 --ops C0,C1 --out "${WORK}/out")
file(READ "${WORK}/out/variants.tsv" _table)
if(NOT _table MATCHES "unreadable:1\tC1\t2\t\tfailed")
    fail("variants.tsv lacks the failed row of the missing file:\n${_table}")
endif()
studio(7 "studio.output.exists" range variants --list "${WORK}/list.txt" --seeds 1 --ops C0,C1 --out "${WORK}/out")
studio(2 "studio.usage" range build --genre Rock --out "${WORK}/p.json")
studio(2 "studio.usage" range screen --genre Rock --out "${WORK}/s.json")
studio(3 "studio.io.range" range build --declaration "${WORK}/none.json" --statistics "${WORK}/none.json" --screen "${WORK}/none.json"
       --e41 "${WORK}/none.json" --genre Rock --out "${WORK}/p.json")

# Decision 260: `midigenesis analyze MIDI --range-profile-file P` reports a prototype profile from a file, labelled
# prototype/unlocked, report only; the same name as --weights is still refused as a target by suggest (above).
file(WRITE "${WORK}/proto.json" "{\"schema\": \"mg.range_profile/1\", \"name\": \"range-rnb\", \"version\": \"range-rnb\", \"genre\": \"RnB\", \"prototype\": true,
 \"terms\": [{\"metric\": \"rhythm.syncopation\", \"side\": \"upper\", \"bound\": 0.9, \"width\": 0.2},
 {\"metric\": \"harmony.scale_alignment\", \"side\": \"lower\", \"bound\": 0.2, \"width\": 0.2},
 {\"metric\": \"melody.range_usage\", \"side\": \"upper\", \"bound\": 1.0, \"width\": 0.3}]}\n")
execute_process(COMMAND "${CLI}" analyze "${MIDI}" --all --range-profile-file "${WORK}/proto.json" OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0 OR NOT _out MATCHES "\"range_report\"" OR NOT _out MATCHES "prototype, unlocked: range-rnb sha256 [0-9a-f]+; report only, never a target"
   OR NOT _out MATCHES "\"composite\": [0-9]")
    fail("analyze --range-profile-file: exit ${_rc}\n${_out}\n${_err}")
endif()
execute_process(COMMAND "${CLI}" analyze "${MIDI}" --range-profile-file "${WORK}/missing.json" OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 3)
    fail("analyze --range-profile-file missing: exit ${_rc}")
endif()

# MG-4917: a variant file with other content is replaced only with --overwrite, and a source of the list never.
file(MAKE_DIRECTORY "${WORK}/keep")
file(COPY_FILE "${MIDI}" "${WORK}/source.mid")
file(WRITE "${WORK}/sources.txt" "source.mid\n")
set(_variants range variants --seeds 1,2 --ops C0,C1,C2,C3,C4,C5,C6,C7,C8,C9 --out "${WORK}/keep")
studio(0 "mg.range_variants/1" ${_variants} --list "${WORK}/sources.txt")
file(SHA256 "${WORK}/source.mid" _source)
file(GLOB _made "${WORK}/keep/${_source}/*.mid")
set(_other "")
foreach(_m ${_made})  # a variant that differs from its source
    file(SHA256 "${_m}" _h)
    if(NOT _h STREQUAL _source)
        set(_other "${_m}")
    endif()
endforeach()
if(_other STREQUAL "")
    message(FATAL_ERROR "range_cli: the fixture song has no changed variant")
endif()
file(SHA256 "${_other}" _variant)
studio(0 "mg.range_variants/1" ${_variants} --list "${WORK}/sources.txt" --overwrite)
file(REMOVE "${WORK}/keep/variants.tsv")
studio(0 "mg.range_variants/1" ${_variants} --list "${WORK}/sources.txt")
file(REMOVE "${WORK}/keep/variants.tsv")
file(WRITE "${_other}" "my own edit")
studio(7 "studio.output.exists" ${_variants} --list "${WORK}/sources.txt")
file(READ "${_other}" _text)
if(NOT _text STREQUAL "my own edit" OR EXISTS "${WORK}/keep/variants.tsv")
    fail("range variants replaced an edited variant or wrote its table")
endif()
studio(0 "mg.range_variants/1" ${_variants} --list "${WORK}/sources.txt" --overwrite)
file(SHA256 "${_other}" _now)
if(NOT _now STREQUAL _variant)
    fail("--overwrite did not make the variant again")
endif()
file(COPY_FILE "${WORK}/source.mid" "${_other}")  # the source itself, kept under the name of its variant
file(WRITE "${WORK}/inside.txt" "${_other}\n")
studio(2 "studio.usage.output_is_input" ${_variants} --list "${WORK}/inside.txt" --overwrite)
file(SHA256 "${_other}" _now)
if(NOT _now STREQUAL _source)
    fail("range variants replaced a source of its list")
endif()

# MG-5064: a dry run says the same, reports 0 written and makes no file and no folder; it is refused where the run is.
file(MAKE_DIRECTORY "${WORK}/dry")
set(_dry range variants --list "${WORK}/sources.txt" --seeds 1 --ops C0,C1 --out "${WORK}/dry")
studio(0 "\"rows\": *2.*\"written\": *0[^0-9]" ${_dry} --dry-run)
file(GLOB_RECURSE _made LIST_DIRECTORIES true "${WORK}/dry/*")
if(_made)
    fail("range variants --dry-run wrote: ${_made}")
endif()
studio(0 "\"written\": *2[^0-9]" ${_dry})
studio(7 "studio.output.exists" ${_dry} --dry-run)

if(_failures)
    message(FATAL_ERROR "range_cli: ${_failures} failure(s)")
endif()
message(STATUS "range_cli: OK")
