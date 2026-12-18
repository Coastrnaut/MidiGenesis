# MG-3527 core.chart_bytes_mg3527: the chart scorer's outputs stay byte-identical while the engine's four
# missing-input fallbacks turn into unknown (FR-006, SC-003). The expected files were recorded at the base revision,
# before any engine edit; they are never re-recorded to make this test pass (lead, 2026-12-18: on a mismatch, stop and
# report).
# Each chart runs `studio chart analyze --json`, `studio chart headroom --json` (against itself; the identity candidate
# against its parent) and `suggest --json` with a reference MIDI exported from the same chart. The exit status, the
# standard output and the standard error of every run are compared byte for byte, except these suggest fields, masked
# on both sides with their reasons (lead, 2026-12-18):
#  - elapsed_seconds: wall time;
#  - reader.executable_sha256: the sha256 of the midigenesis executable itself, so it changes with every rebuild;
#  - fixed_timing.proof.inputs.reader_sha256: the same executable hash, as an input of the timing proof;
#  - fixed_timing.proof.proof_sha256: the hash of that proof, which includes the executable hash.
# Inputs: -DCORE= (midigenesis_studio_core) -DEXE= (midigenesis) -DSRC= (repo root) -DEXPECTED= -DWORK=
#         -DRECORD=ON writes the expected files instead of comparing.
cmake_minimum_required(VERSION 3.25)
set(ENV{QT_QPA_PLATFORM} offscreen)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
if(RECORD)
    file(MAKE_DIRECTORY "${EXPECTED}")
endif()
set(_failures 0)
set(_runs 0)
set(F "${SRC}/tests/fixtures/chart")
# name|path|dialect|lead lane
set(charts
    "funk-002|${F}/funk-002.mgchart|funk|CLAV"
    "industrial-035|${F}/industrial-035.mgchart|industrial|LEAD"
    "parent|${F}/identity/parent.mgchart|funk|LEAD"
    "cand-pitch|${F}/identity/cand-pitch.mgchart|funk|LEAD"
    "stepwise|${F}/unknown/stepwise.mgchart|funk|LEAD"
    "single|${F}/unknown/single.mgchart|funk|LEAD"
    "unison|${F}/unknown/unison.mgchart|funk|LEAD"
    "offbeat|${F}/unknown/offbeat.mgchart|funk|LEAD")
foreach(row IN LISTS charts)
    string(REPLACE "|" ";" row "${row}")
    list(GET row 0 name)
    list(GET row 1 path)
    list(GET row 2 dialect)
    list(GET row 3 lead)
    file(COPY_FILE "${path}" "${WORK}/${name}.mgchart")
endforeach()
# Runs one command in WORK (relative paths only, so no output names a machine path) and compares or records it.
function(capture tag)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    # suggest reports its own wall time; that field is masked when recording and comparing.
    string(REGEX REPLACE "\"elapsed_seconds\":[0-9.eE+-]+" "\"elapsed_seconds\":\"<masked>\"" out "${out}")
    set(have "exit ${rc}\n--- stdout\n${out}--- stderr\n${err}")
    math(EXPR n "${_runs} + 1")
    set(_runs ${n} PARENT_SCOPE)
    if(RECORD)
        file(WRITE "${EXPECTED}/${tag}.txt" "${have}")
        return()
    endif()
    if(NOT EXISTS "${EXPECTED}/${tag}.txt")
        message(STATUS "FAIL: ${tag}: no recorded expected file")
        math(EXPR f "${_failures} + 1")
        set(_failures ${f} PARENT_SCOPE)
        return()
    endif()
    file(READ "${EXPECTED}/${tag}.txt" want)
    # The three executable-dependent hashes (see the header) are masked on both sides, so the recording stays as taken.
    foreach(key executable_sha256 reader_sha256 proof_sha256)
        string(REGEX REPLACE "\"${key}\":\"[0-9a-f]+\"" "\"${key}\":\"<masked>\"" have "${have}")
        string(REGEX REPLACE "\"${key}\":\"[0-9a-f]+\"" "\"${key}\":\"<masked>\"" want "${want}")
    endforeach()
    if(NOT have STREQUAL want)
        file(WRITE "${WORK}/${tag}.actual.txt" "${have}")
        message(STATUS "FAIL: ${tag}: output differs from the recording (actual in ${WORK}/${tag}.actual.txt)")
        math(EXPR f "${_failures} + 1")
        set(_failures ${f} PARENT_SCOPE)
    endif()
endfunction()
foreach(row IN LISTS charts)
    string(REPLACE "|" ";" row "${row}")
    list(GET row 0 name)
    list(GET row 2 dialect)
    list(GET row 3 lead)
    set(original "${name}.mgchart")
    if(name STREQUAL "cand-pitch")
        set(original "parent.mgchart")
    endif()
    capture("${name}.analyze" "${CORE}" studio chart analyze "${name}.mgchart" --dialect ${dialect} --weights ${dialect} --json)
    capture("${name}.headroom" "${CORE}" studio chart headroom "${name}.mgchart" --original "${original}"
            --dialect ${dialect} --weights ${dialect} --json)
    execute_process(COMMAND "${EXE}" midi-export "${name}.mgchart" --dialect ${dialect} --out "${name}.mid" --credit "Fixture credit"
                    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    if(NOT rc EQUAL 0)
        message(STATUS "FAIL: ${name}: midi-export exit ${rc}")
        math(EXPR _failures "${_failures} + 1")
    endif()
    capture("${name}.suggest" "${EXE}" suggest "${name}.mgchart" --reference-midi "${name}.mid" --dialect ${dialect}
            --weights ${dialect} --lead ${lead} --json)
endforeach()
if(RECORD)
    message(STATUS "chart_bytes_mg3527: recorded ${_runs} outputs in ${EXPECTED}")
elseif(_failures GREATER 0)
    message(FATAL_ERROR "chart_bytes_mg3527: ${_failures} of ${_runs} outputs differ")
else()
    message(STATUS "chart_bytes_mg3527: OK (${_runs} outputs byte-identical)")
endif()
