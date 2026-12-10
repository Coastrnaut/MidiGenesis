# oracle.stats_bootstrap_mc (MG-1048, R8F33-AC05), CMake script mode, judged by exit code:
#   cmake -DORACLE=<mg_oracle_stats_methods> -DREFERENCE=<tests/r6/stats/reference> -DWORK=<scratch dir> -P StatsBootstrapMc.cmake
# 1. Monte Carlo against the exact bootstrap distribution: every MG-721 `percentile_bootstrap_ci` and
#    `cluster_bootstrap_ci` case with `exact_distribution` is run on the oracle's own PCG32 stream (seed 20261209,
#    stream 54, 200,000 resamples); each bound must lie within max(0.02 x exact width, 3 x SE) of the exact quantile
#    (research R3, frozen before any run; the oracle prints both terms).
# 2. Consistency rows: Monte Carlo output equals exact mode on the oracle's own exported draws (`--export-indices`, then
#    `--indices`) for the percentile, cluster and BCa methods.
cmake_minimum_required(VERSION 3.25)
foreach(v ORACLE REFERENCE WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "usage: cmake -DORACLE=<exe> -DREFERENCE=<dir> -DWORK=<dir> -P StatsBootstrapMc.cmake")
    endif()
endforeach()
set(MC --mc-seed 20261209 --mc-stream 54 --mc-resamples 200000)
set(failures "")

foreach(m percentile_bootstrap_ci cluster_bootstrap_ci)
    execute_process(COMMAND "${ORACLE}" ${m} --mc-reference "${REFERENCE}/${m}.json" ${MC}
        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
    message("--- ${m} Monte Carlo ---\n${o}${e}")
    if(NOT rc STREQUAL "0")
        list(APPEND failures "${m}: a Monte Carlo bound is outside its tolerance or no case ran (exit ${rc})")
    endif()
endforeach()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(d20 "[0.8, -0.3, 1.4, 0.2, 2.1, -0.9, 0.6, 1.1, 0.4, -0.2, 3.0, 0.7, -1.2, 0.9, 1.6, 0.3, -0.5, 2.4, 0.1, 1.3]")
set(rows "percentile_bootstrap_ci|{\"units\": [0.3, 1.1, 2.0, 2.4, 3.7, 5.2]}"
         "cluster_bootstrap_ci|{\"clusters\": [[0.2, 1.0], [2.5, 3.1, 2.9], [-0.4], [1.7, 4.0]]}"
         "bca_ci|{\"diffs\": ${d20}}")
set(nconsistent 0)
foreach(row IN LISTS rows)
    string(FIND "${row}" "|" bar)
    string(SUBSTRING "${row}" 0 ${bar} m)
    math(EXPR bar "${bar} + 1")
    string(SUBSTRING "${row}" ${bar} -1 args)
    file(WRITE "${WORK}/${m}.json" "{\"method\": \"${m}\", \"cases\": [{\"name\": \"consistency\", \"args\": ${args}}]}\n")
    execute_process(COMMAND "${ORACLE}" ${m} --in "${WORK}/${m}.json" --mc-seed 20261209 --mc-stream 54
        --mc-resamples 2000 --export-indices "${WORK}/${m}.indices.txt" RESULT_VARIABLE rc1 OUTPUT_VARIABLE mc ERROR_VARIABLE e1 TIMEOUT 120)
    execute_process(COMMAND "${ORACLE}" ${m} --in "${WORK}/${m}.json" --indices "${WORK}/${m}.indices.txt"
        RESULT_VARIABLE rc2 OUTPUT_VARIABLE ex ERROR_VARIABLE e2 TIMEOUT 120)
    message("--- ${m} consistency ---\nMonte Carlo: ${mc}${e1}exact on its export: ${ex}${e2}")
    if(rc1 STREQUAL "0" AND rc2 STREQUAL "0" AND mc STREQUAL ex AND NOT mc STREQUAL "")
        math(EXPR nconsistent "${nconsistent} + 1")
    else()
        list(APPEND failures "${m}: Monte Carlo output differs from exact mode on its own exported draws (exit ${rc1}/${rc2})")
    endif()
endforeach()

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "oracle stats bootstrap mc failed:\n  ${f}")
endif()
message("oracle stats bootstrap mc: MG-721 exact distributions within tolerance, ${nconsistent}/3 consistency rows equal")
