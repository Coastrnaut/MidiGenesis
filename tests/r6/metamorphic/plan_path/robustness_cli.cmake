# MG-716 (R6-142) cli.r6_brief_robustness: runs the brief-perturbation robustness harness on a bounded subset through
# `midigenesis_ws studio song create` (offline arm: main-01 and main-08 with their paraphrases; labelled mock arm:
# main-01), twice, requires byte-identical reports, then checks the report (every mock row labelled `mock`, no provider
# other than offline or mock). Prints "cli.r6_brief_robustness: OK" only after every step passed; any failure stops with
# FATAL_ERROR before that line. Offline: the built midigenesis_ws and a local mock script only.
# MG-886: also requires 0 silent tempo defaults in the report and the song create warning for an unusable tempo phrase.
#   cmake -DPYTHON=<python> -DWS=<midigenesis_ws> -DROOT=<repo> -DWORK=<dir> -P tests/r6/metamorphic/plan_path/robustness_cli.cmake
cmake_minimum_required(VERSION 3.25)
foreach(v PYTHON WS ROOT WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "robustness_cli.cmake: -D${v}=... is required")
    endif()
endforeach()
set(script "${ROOT}/scripts/experiments/validity.py")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

foreach(n 1 2)
    execute_process(COMMAND "${PYTHON}" -I "${script}" robustness run --ws "${WS}" --out "${WORK}/report-${n}.json"
                            --work "${WORK}/run-${n}" --briefs main-01,main-08 --mock-briefs main-01
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 420)
    message(STATUS "run ${n}: ${out}")
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "robustness run ${n} exited ${rc}: ${out}${err}")
    endif()
    if(NOT out MATCHES "brief robustness: [0-9]+ pairs, .*mock rows labelled ([0-9]+)/([0-9]+)")
        message(FATAL_ERROR "robustness run ${n}: no summary line: ${out}")
    endif()
    if(NOT CMAKE_MATCH_1 EQUAL CMAKE_MATCH_2 OR CMAKE_MATCH_2 EQUAL 0)
        message(FATAL_ERROR "robustness run ${n}: mock rows labelled ${CMAKE_MATCH_1}/${CMAKE_MATCH_2}")
    endif()
endforeach()

file(SHA256 "${WORK}/report-1.json" h1)
file(SHA256 "${WORK}/report-2.json" h2)
if(NOT h1 STREQUAL h2)
    message(FATAL_ERROR "the two reports differ (${h1} vs ${h2}): the report is not deterministic")
endif()

execute_process(COMMAND "${PYTHON}" -I "${script}" robustness check-report "${WORK}/report-1.json"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
if(NOT rc EQUAL 0 OR NOT out MATCHES "brief robustness report: OK")
    message(FATAL_ERROR "check-report exited ${rc}: ${out}${err}")
endif()
message(STATUS "report sha256 ${h1}")

# MG-886: the offline plan path reads every stated tempo form, so the report has no silent tempo default.
file(READ "${WORK}/report-1.json" report)
string(JSON tempo_silent ERROR_VARIABLE jerr GET "${report}" totals tempo silent_defaults)
if(jerr OR NOT tempo_silent EQUAL 0)
    message(FATAL_ERROR "the report has ${tempo_silent} silent tempo defaults (expected 0) ${jerr}")
endif()

# MG-886: a tempo phrase that cannot be used is announced by song create with the tempo the plan uses.
file(MAKE_DIRECTORY "${WORK}/tempo_warning")
file(WRITE "${WORK}/tempo_warning/brief.json" "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"a slow ballad, tempo 2\"}")
execute_process(COMMAND "${WS}" import "${ROOT}/tests/fixtures/mgl/valid/reference_plan.json" --into "${WORK}/tempo_warning/proj" --json
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "tempo warning: import exited ${rc}: ${err}")
endif()
execute_process(COMMAND "${WS}" studio song create --brief brief.json --until plan --project proj --json
                WORKING_DIRECTORY "${WORK}/tempo_warning" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "tempo warning: song create exited ${rc}: ${out}${err}")
endif()
if(NOT out MATCHES "tempo phrase 'tempo 2' not used [(]outside 20[.][.]300 BPM[)]; the plan uses [0-9]+ BPM")
    message(FATAL_ERROR "tempo warning: song create did not announce the unused tempo phrase: ${out}")
endif()
message("cli.r6_brief_robustness: OK")
