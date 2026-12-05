# Driver of the independent statistics oracles (MG-863, R6-287), CMake script mode:
#   cmake -DORACLE=<mg_oracle_stats> -DKIND=<calibration|ranking|study|validity|song-fit> -DTOOL=<product program>
#         [-DPROGRAM=<sub-program>] -DWORK=<dir> [-DLAB=<lab songs dir>] -P StatsOracle.cmake
# Runs `oracle plan`, every planned product step (StatsSteps.cmake), then `oracle check`, whose output carries the CTest
# pass expression. Portable: standard CMake only, no cmd or powershell.
cmake_minimum_required(VERSION 3.25)

foreach(v ORACLE KIND TOOL WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "StatsOracle.cmake: -D${v}= is required")
    endif()
endforeach()
if(NOT DEFINED PROGRAM)
    set(PROGRAM "")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/StatsSteps.cmake")

set(extra "")
if(DEFINED LAB)
    list(APPEND extra --lab "${LAB}")
endif()
stats_oracle_plan("${WORK}" ${KIND} ${extra})
stats_oracle_run_steps("${WORK}" "${TOOL}" "${PROGRAM}")
execute_process(COMMAND "${ORACLE}" check ${KIND} "${WORK}" ${extra} RESULT_VARIABLE rc TIMEOUT 600)
if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "stats oracle: check ${KIND} failed (${rc})")
endif()
