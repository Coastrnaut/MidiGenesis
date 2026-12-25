cmake_minimum_required(VERSION 3.25)
# MG-1355 SC-004: `studio lab propose-fuzz` opens no connection and starts no program. `mg_repo_check offline-probe watch`
# samples the machine's connection tables and the process tree of the command while it runs.
#   cmake -DREPO_CHECK=<mg_repo_check> -DWS=<midigenesis_ws> -DROOT=<repository> -P lab_propose_fuzz_offline.cmake
set(failures "")

# watch(<command...>): sets rc, report, programs (the command and everything it started), endpoints and samples
macro(watch)
    execute_process(COMMAND "${REPO_CHECK}" offline-probe --root "${ROOT}" watch --deny-loopback --deny-listeners --timeout 120
                            -- ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE report ERROR_VARIABLE errors TIMEOUT 150)
    string(JSON programs ERROR_VARIABLE e1 GET "${report}" pids_seen)
    string(JSON endpoints ERROR_VARIABLE e2 LENGTH "${report}" endpoints)
    string(JSON samples ERROR_VARIABLE e3 GET "${report}" samples)
endmacro()

watch("${WS}" studio lab propose-fuzz --json)
if(NOT rc STREQUAL "0" OR NOT programs STREQUAL "1" OR NOT endpoints STREQUAL "0" OR NOT samples GREATER 1)
    list(APPEND failures "propose-fuzz: want exit 0, 1 program, 0 endpoints and at least 2 samples: ${rc} ${report}${errors}")
endif()

# The planted command starts one more program: the same watcher must see it.
watch("${CMAKE_COMMAND}" -E env "${CMAKE_COMMAND}" -E sleep 1)
if(NOT rc STREQUAL "0" OR NOT programs GREATER 1)
    list(APPEND failures "planted second program: the watcher saw ${programs}: ${rc} ${report}${errors}")
endif()

if(failures)
    list(JOIN failures "\n  " text)
    message(FATAL_ERROR "propose-fuzz offline FAILED:\n  ${text}")
endif()
message(STATUS "propose-fuzz offline: OK")
