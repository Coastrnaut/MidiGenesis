# MG-3683 amendment 001: the opt-in legacy reader of chart-extract, chart-write, chart-replace and midi-export on a planted
# chart (the industrial-035 dev fixture plus a reference to a pattern that does not exist: a checker error the archived
# charts of the 400 also carry, read by chart analyze). Strict mode refuses it unchanged; --legacy-reader extracts,
# writes back with no edit to the same MIDI, round-trips one planted octave edit, replaces, exports, names the mode in
# every result, and refuses a field that is not true.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "${ARGN}: expected ${expected}, got ${status}\n${reply}\n${err}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
function(expect what)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "${what}")
    endif()
endfunction()
file(READ "${FIXTURE}" chart)
string(REPLACE "1-4 riffA, bassA, gR2, answA, gtsSq, subR, seqA, anvA" "1-4 riffA, bassA, gR2, answA, gtsSq, subR, seqA, anvA, ghostPat"
       planted "${chart}")
expect("the fixture line to plant on exists" NOT planted STREQUAL chart)
set(P "${DIR}/planted.mgchart")
file(WRITE "${P}" "${planted}")
set(X chart-extract "${P}" --dialect industrial --lane BASS --section 3 --boundary-policy preserve)

# Strict: unchanged refusals.
run(5 ${X})
expect("strict extract refuses: ${err}" err MATCHES "chart.extract.base")
run(4 midi-export "${P}" --dialect industrial --out "${DIR}/strict.mid")
expect("strict midi-export writes nothing" NOT EXISTS "${DIR}/strict.mid")

# Legacy extract names the mode.
run(0 ${X} --legacy-reader --out "${DIR}/req.json")
string(JSON mode GET "${out}" reader mode)
string(JSON tol GET "${out}" reader tolerated_errors)
string(JSON amd GET "${out}" reader amendment)
expect("extract reader: ${out}" mode STREQUAL "legacy" AND tol GREATER 0 AND amd STREQUAL "MG-3683/001")
string(JSON req GET "${out}" request)
expect("the request carries no reader field" NOT req MATCHES "legacy_reader")

# No-edit write back: the same MIDI as the base under the legacy midi-export.
run(0 chart-write "${DIR}/req.json" --base "${P}" --legacy-reader --out "${DIR}/same.mgchart")
string(JSON wmode GET "${out}" reader mode)
expect("write reader: ${wmode}" wmode STREQUAL "legacy")
run(0 midi-export "${P}" --dialect industrial --legacy-reader --out "${DIR}/base.mid")
expect("legacy midi-export names the mode: ${err}" err MATCHES "reader: legacy \\(MG-3683/001\\), tolerated_errors=[1-9]" AND err MATCHES "tolerated \\(legacy reader\\)")
run(0 midi-export "${DIR}/same.mgchart" --dialect industrial --legacy-reader --out "${DIR}/same.mid")
file(SHA256 "${DIR}/base.mid" h1)
file(SHA256 "${DIR}/same.mid" h2)
expect("no-edit write keeps the MIDI" h1 STREQUAL h2)
run(0 midi-export "${P}" --dialect industrial --legacy-reader --reader-check)
string(JSON rmode GET "${out}" reader mode)
expect("reader-check names the mode" rmode STREQUAL "legacy")

# One planted edit: the first note an octave up round-trips as exactly that change.
file(READ "${DIR}/req.json" r)
string(JSON p0 GET "${r}" notes 0 pitch)
math(EXPR p1 "${p0} + 12")
string(JSON r SET "${r}" notes 0 pitch "${p1}")
file(WRITE "${DIR}/edit.json" "${r}")
run(0 chart-write "${DIR}/edit.json" --base "${P}" --legacy-reader --out "${DIR}/edit.mgchart")
string(JSON nrem LENGTH "${out}" removed)
string(JSON nadd LENGTH "${out}" added)
expect("one note changed: ${out}" nrem EQUAL 1 AND nadd EQUAL 1)
run(0 chart-extract "${DIR}/edit.mgchart" --dialect industrial --lane BASS --section 3 --boundary-policy preserve --legacy-reader)
string(JSON q0 GET "${out}" request notes 0 pitch)
string(JSON n0 LENGTH "${out}" request notes)
string(JSON m0 LENGTH "${r}" notes)
expect("the edit reads back: ${q0} vs ${p1}" q0 EQUAL p1 AND n0 EQUAL m0)

# chart-replace with the legacy reader; strict refuses the same request.
file(SHA256 "${P}" psha)
string(JSON notes GET "${r}" notes)
file(WRITE "${DIR}/replace.json" "{\"schema\":\"mg.chart.replace/1\",\"dialect\":\"industrial\",\"source_sha256\":\"${psha}\",\"scopes\":[{\"lane\":\"BASS\",\"section\":3,\"notes\":${notes}}]}")
run(5 chart-replace "${DIR}/replace.json" --base "${P}")
expect("strict replace refuses: ${err}" err MATCHES "chart.replace.base")
run(0 chart-replace "${DIR}/replace.json" --base "${P}" --legacy-reader --out "${DIR}/replaced.mgchart")
string(JSON pmode GET "${out}" reader mode)
expect("replace reader" pmode STREQUAL "legacy")

# A legacy_reader field that is not true is refused.
string(JSON bad SET "${r}" legacy_reader "false")
file(WRITE "${DIR}/bad.json" "${bad}")
run(5 chart-write "${DIR}/bad.json" --base "${P}")
expect("non-true field refused: ${err}" err MATCHES "chart.write.legacy_reader")

message(STATUS "cli.chart_legacy_reader: OK")
