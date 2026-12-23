cmake_minimum_required(VERSION 3.25)
# MG-4221 on the user's way, with the made-up charts of tests/fixtures/chart_hits:
#   - without a HITS line `midigenesis midi-export` writes the bytes of midi-golden.tsv (written by the program before MG-4221),
#     prints nothing on standard error, counts no warning and exits 0, also with --strict-warnings, although a soft hit replaces
#     loud ones; `midigenesis_ws studio chart check --json` (when WS is given) names them in one note and accepts the chart;
#   - with `HITS louder` the export writes other bytes and the check has no such note;
#   - with another word the export exits 4, names the line and writes no file.
# cmake -DEXE=<midigenesis> [-DWS=<midigenesis_ws>] -DFIXTURES=<tests/fixtures> -DDIR=<work> -P chart_louder_hit.cmake
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
set(quiet "midi-export: warnings=0 unplayed_controls=0 programs=0")

function(expect what)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "cli.chart_louder_hit: ${what}")
    endif()
endfunction()

# Exports `chart`; sets status, out, err, sha, silent (nothing on standard error) and made (a file was written) in the caller.
function(export chart mid)
    execute_process(COMMAND "${EXE}" midi-export "${chart}" --dialect funk --out "${mid}" ${ARGN}
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    string(STRIP "${o}" o)
    string(STRIP "${e}" e)
    set(hash "")
    set(silent NO PARENT_SCOPE)
    set(made NO PARENT_SCOPE)
    if(e STREQUAL "")
        set(silent YES PARENT_SCOPE)
    endif()
    if(EXISTS "${mid}")
        file(SHA256 "${mid}" hash)
        set(made YES PARENT_SCOPE)
    endif()
    set(status "${rc}" PARENT_SCOPE)
    set(out "${o}" PARENT_SCOPE)
    set(err "${e}" PARENT_SCOPE)
    set(sha "${hash}" PARENT_SCOPE)
endfunction()

# Checks `chart`; sets notes (how many of MG-4221), message and rules in the caller. The chart must be accepted.
function(check chart)
    execute_process(COMMAND "${WS}" studio chart check "${chart}" --dialect funk --json
                    RESULT_VARIABLE rc OUTPUT_VARIABLE reply ERROR_VARIABLE e)
    expect("${chart}: studio chart check exits ${rc}: ${e}" rc EQUAL 0)
    string(JSON accepted GET "${reply}" result accepted)
    expect("${chart} is accepted: ${reply}" accepted)
    string(JSON warnings GET "${reply}" result counts warning)
    expect("${chart} has no warning: ${reply}" warnings EQUAL 0)
    string(JSON id GET "${reply}" result rules)
    string(JSON n LENGTH "${reply}" result findings)
    set(found 0)
    set(text "")
    if(n GREATER 0)
        math(EXPR last "${n} - 1")
        foreach(i RANGE ${last})
            string(JSON code GET "${reply}" result findings ${i} code)
            if(code STREQUAL "chart.note.louder_hit_lost")
                math(EXPR found "${found} + 1")
                string(JSON text GET "${reply}" result findings ${i} message)
                string(JSON severity GET "${reply}" result findings ${i} severity)
                expect("the finding is a note: ${reply}" severity STREQUAL "note")
            endif()
        endforeach()
    endif()
    set(notes ${found} PARENT_SCOPE)
    set(message "${text}" PARENT_SCOPE)
    set(rules "${id}" PARENT_SCOPE)
endfunction()

set(chart "${FIXTURES}/chart_hits/funk.loud_first.mgchart")
file(STRINGS "${FIXTURES}/chart_hits/midi-golden.tsv" golden REGEX "^funk\\.loud_first\\.mgchart\tfunk\t1\t")
string(REGEX MATCH "[0-9a-f]+$" before "${golden}")
string(LENGTH "${before}" length)
expect("the golden row of SEED 1" length EQUAL 64)

export("${chart}" "${DIR}/plain.mid")
expect("the export without the line is as before: ${status} ${out} ${err} ${sha}"
       status EQUAL 0 AND out STREQUAL quiet AND silent AND sha STREQUAL before)
export("${chart}" "${DIR}/strict.mid" --strict-warnings)
expect("--strict-warnings writes it too: ${status} ${out} ${err}" status EQUAL 0 AND silent AND sha STREQUAL before)

file(READ "${chart}" text)
string(REPLACE "SEED 1" "SEED 1\nHITS louder" louder "${text}")
file(WRITE "${DIR}/louder.mgchart" "${louder}")
export("${DIR}/louder.mgchart" "${DIR}/louder.mid")
expect("the export with the line: ${status} ${out} ${err}" status EQUAL 0 AND out STREQUAL quiet AND silent)
expect("the line changes the MIDI" NOT sha STREQUAL before AND made)

string(REPLACE "SEED 1" "SEED 1\nHITS softer" softer "${text}")
file(WRITE "${DIR}/softer.mgchart" "${softer}")
export("${DIR}/softer.mgchart" "${DIR}/softer.mid")
expect("another word is refused: ${status} ${out} ${err}" status EQUAL 4 AND NOT made AND err MATCHES "line 5: .*HITS line \\(known: louder\\)")

if(WS)
    check("${chart}")
    expect("one note names both lines and three steps: ${notes} ${message}"
           notes EQUAL 1 AND message MATCHES "hit of line 7 is not in the MIDI" AND message MATCHES "softer hit of line 9" AND message MATCHES "at 3 step")
    expect("the check names its new rules: ${rules}" rules STREQUAL "mgchart-check/16")
    check("${DIR}/louder.mgchart")
    expect("no note with the line: ${message}" notes EQUAL 0)
endif()
message(STATUS "cli.chart_louder_hit: OK")
