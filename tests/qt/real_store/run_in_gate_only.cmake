# MG-4831: starts the check of the real Windows key store only in the gate (cmake/gate.cmake sets MG_GATE_RUN=1) or on
# GitHub Actions. Anywhere else CTest reports the test as skipped. Both marks are read when the test starts, not at configure.
#   cmake -DPROGRAM=<mg_qt_tests> -DMODE=check|clean [-DWS=<midigenesis_ws> -DWORK=<folder>] -P run_in_gate_only.cmake
cmake_minimum_required(VERSION 3.25)
if(NOT "$ENV{MG_GATE_RUN}" STREQUAL "1" AND NOT "$ENV{GITHUB_ACTIONS}" STREQUAL "true")
    message("SKIPPED: the real Windows key store is used only in the gate and in CI")
    return()
endif()
set(arguments ${MODE})
if(MODE STREQUAL "check")
    list(APPEND arguments "${WS}" "${WORK}")
endif()
execute_process(COMMAND "${PROGRAM}" windows_real_store_check ${arguments} RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "windows_real_store_check ${MODE}: exit ${result}")
endif()
