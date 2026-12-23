# MG-3749: one exit code for bad arguments (2) and one for refusals by a rule (5) on the listed commands. AC-1: an
# unknown option exits 2 on chart-extract, chart-write, chart-morph, chart-replace, chart, occurrences and analyze.
# AC-2: the planted CLAV section 1 straddle exits 5 with chart.extract.straddle. AC-3: analyze --weights nosuch exits 2
# naming the value. An unknown lane exits 2 and lists the lane codes. The usage names the codes.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "midigenesis ${ARGN}: expected ${expected}, got ${status}\n${reply}\n${err}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
run(0 midi-export "${FIXTURE}" --dialect funk --out "${DIR}/a.mid")
run(0 chart-extract "${FIXTURE}" --dialect funk --section 3 --lane BASS --boundary-policy preserve --out "${DIR}/req.json")

# AC-1
foreach(cmd "chart-extract;${FIXTURE}" "chart-write;${DIR}/req.json" "chart-morph;${DIR}/req.json" "chart-replace;${DIR}/req.json"
            "chart;check" "occurrences;list" "analyze;${DIR}/a.mid")
    run(2 ${cmd} --nosuch)
    if(NOT err MATCHES "--nosuch")
        message(FATAL_ERROR "the unknown option is not named: ${err}")
    endif()
endforeach()

# AC-2
run(5 chart-extract "${FIXTURE}" --dialect funk --section 1 --lane CLAV)
if(NOT err MATCHES "\\[chart\\.extract\\.straddle\\]")
    message(FATAL_ERROR "expected the straddle refusal: ${err}")
endif()

# AC-3
run(2 analyze "${DIR}/a.mid" --weights nosuch)
if(NOT err MATCHES "nosuch" OR NOT out STREQUAL "")
    message(FATAL_ERROR "expected a refusal naming nosuch and no result: ${err} / ${out}")
endif()
run(0 analyze "${DIR}/a.mid" --weights funk)

# Unknown lanes are bad arguments with the codes listed.
run(2 chart-extract "${FIXTURE}" --dialect funk --section 2 --lane NOPE)
if(NOT err MATCHES "chart\\.extract\\.lane.*CLAV")
    message(FATAL_ERROR "the lane codes are not listed: ${err}")
endif()
run(2 chart-morph "${FIXTURE}" --dialect funk --section 2 --lane NOPE)
if(NOT err MATCHES "chart\\.extract\\.lane.*CLAV")
    message(FATAL_ERROR "chart-morph does not list the lane codes: ${err}")
endif()

execute_process(COMMAND "${EXE}" OUTPUT_VARIABLE usage ERROR_QUIET)
if(NOT usage MATCHES "exit codes: 0 ok, 2 bad argument[^\n]*5 refused by a rule")
    message(FATAL_ERROR "the usage does not name the exit codes")
endif()

# MG-4283: the names that the usage lists for exit 5 do end with 5, and it lists the commands that end with 1 (or 7).
foreach(cmd "--preset;nosuch" "--preset;lofi_hiphop;--strategy;bass=nosuch" "--preset;lofi_hiphop;--strategy;norole=bass_octave"
            "--preset;lofi_hiphop;--key;H:major" "--preset;lofi_hiphop;--instruments;kazoo")
    run(5 generate ${cmd} --out "${DIR}/never.mid")
endforeach()
string(REGEX MATCH "exit codes: 0 ok[^\n]*" line "${usage}")
foreach(part "2 bad argument (unknown option or value, unknown lane or weights profile)"
             "5 refused by a rule (also an unknown preset, strategy, role, key or instrument)" "1 nothing written (export-guided)")
    string(FIND "${line}" "${part}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "the usage lacks '${part}': ${line}")
    endif()
endforeach()
# MG-4283: `mgl compile` takes these three options, and the usage of `midigenesis mgl` names them.
execute_process(COMMAND "${EXE}" mgl OUTPUT_QUIET ERROR_VARIABLE mgl)
string(REGEX MATCH "midigenesis mgl compile PLAN.*midigenesis mgl inspect" compile "${mgl}")
foreach(option --guard-pad-bass --no-guard-pad-bass --one-note-riff)
    string(FIND "${compile}" "${option}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "the usage of mgl compile lacks ${option}")
    endif()
endforeach()
message(STATUS "exit_codes: OK")
