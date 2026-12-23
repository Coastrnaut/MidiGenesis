cmake_minimum_required(VERSION 3.25)
# MG-4363 FR-011 (reader AA fault 4), Linux and macOS: a studio command whose standard output is a pipe that the reader
# has closed ends with exit 3 and the one sentence on standard error, not by SIGPIPE. `studio --help --json` (the whole
# catalog, far larger than a pipe's buffer) is written into a pipe whose reader (`true`) reads nothing and ends, so the
# write fails with EPIPE. Windows reports a closed pipe as a write error already; the test is registered on Linux and
# macOS only. Planted fault: C:/GIT/MidiGenesis-tmp/agent-alias-scratch/planted-4363-sigpipe.patch (the two lines that
# ignore SIGPIPE removed) -> the command is killed by the signal and this script fails.
# Usage: cmake -DWS=<midigenesis_ws> -P stdout_closed_pipe.cmake
if(NOT WS)
    message(FATAL_ERROR "cli.mg4363.stdout_closed_pipe: give -DWS")
endif()
find_program(TRUE_PROGRAM true)
if(NOT TRUE_PROGRAM)
    message(FATAL_ERROR "cli.mg4363.stdout_closed_pipe: the program true is missing")
endif()
execute_process(COMMAND "${WS}" studio --help --json OUTPUT_VARIABLE catalog RESULT_VARIABLE whole)
string(LENGTH "${catalog}" size)
if(NOT whole EQUAL 0 OR size LESS 262144)
    message(FATAL_ERROR "cli.mg4363.stdout_closed_pipe: the catalog (${size} bytes, exit ${whole}) must be larger than a pipe buffer (256 KiB)")
endif()
execute_process(COMMAND "${WS}" studio --help --json COMMAND "${TRUE_PROGRAM}" RESULTS_VARIABLE codes ERROR_VARIABLE err)
list(GET codes 0 code)
if(NOT code STREQUAL "3")
    message(FATAL_ERROR "cli.mg4363.stdout_closed_pipe: the catalog into a closed pipe ended with '${code}', not exit 3 (a signal, or a silent end)")
endif()
if(NOT err MATCHES "error: studio[.]io[.]stdout: standard output could not be written")
    message(FATAL_ERROR "cli.mg4363.stdout_closed_pipe: the sentence is missing on standard error: ${err}")
endif()
message(STATUS "cli.mg4363.stdout_closed_pipe: OK")
