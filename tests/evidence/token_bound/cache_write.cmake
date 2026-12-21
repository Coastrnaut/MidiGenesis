# MG-1330 (CAP-0044, AC-4): a study's usage file holds the cache-write tokens of every request, and a file or row that lost
# them is refused by name. The rows come from the study's own writer; nothing is sent.
#   cmake -DEXE=<mg_evidence> -DWRITER=<mg_core_tests> -DSRC=<tests/evidence/token_bound> -DWORK=<dir> -P cache_write.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(usage "${WORK}/usage.tsv")
execute_process(COMMAND "${WRITER}" study_cache_write_check "${usage}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE o)
if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "the study writer failed (${rc}): ${o}")
endif()
file(READ "${SRC}/fixtures/prices.json" prices)
string(REPLACE "\"cache_write_5m\"" "\"cache_write_5m\", \"cache_write_1h\"" prices "${prices}")
file(WRITE "${WORK}/prices.json" "${prices}")
file(READ "${usage}" text)
set(tab "\t")

# 1: 30 cache-write tokens, 10 of them long-lived, are written as 20 and 10. 3: a request without usage has dashes.
string(FIND "${text}" "r1${tab}L1${tab}wire-worst/1${tab}100000${tab}100${tab}5${tab}20${tab}10${tab}7${tab}" reported)
string(FIND "${text}" "r2${tab}L1${tab}wire-worst/1${tab}100000${tab}-${tab}-${tab}-${tab}-${tab}-${tab}" unreported)
if(reported EQUAL -1 OR unreported EQUAL -1)
    message(FATAL_ERROR "the study rows lack the cache-write tokens:\n${text}")
endif()

function(read_usage name content)
    file(WRITE "${WORK}/${name}.tsv" "${content}")
    execute_process(COMMAND "${EXE}" token-bound --check --in "${WORK}/${name}.tsv" --prices "${WORK}/prices.json"
                            --ended-lanes "${SRC}/fixtures/ended-lanes.tsv" --out "${WORK}/${name}.json" --json
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    set(rc "${rc}" PARENT_SCOPE)
    set(said "${o}${e}" PARENT_SCOPE)
endfunction()

read_usage(whole "${text}")
if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "the whole file is refused (${rc}): ${said}")
endif()

# 2: a header without a cache-write column, then a row whose cache-write count is gone.
foreach(column IN ITEMS cache_write_5m cache_write_1h)
    string(REPLACE "${column}${tab}" "" planted "${text}")
    read_usage(no_${column} "${planted}")
    if(rc STREQUAL "0" OR NOT said MATCHES "token_bound.missing_column" OR NOT said MATCHES "column ${column}")
        message(FATAL_ERROR "a file without ${column}: exit ${rc}: ${said}")
    endif()
endforeach()
string(REPLACE "${tab}5${tab}20${tab}10${tab}" "${tab}5${tab}-${tab}-${tab}" planted "${text}")
read_usage(lost_count "${planted}")
if(rc STREQUAL "0" OR NOT said MATCHES "token_bound.partial_usage" OR NOT said MATCHES "row r1")
    message(FATAL_ERROR "a row without its cache-write count: exit ${rc}: ${said}")
endif()
message(STATUS "study cache writes: OK")
