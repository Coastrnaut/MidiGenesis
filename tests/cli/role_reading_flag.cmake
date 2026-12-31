# MG-4724 cli.role_reading_flag: `--role-reading program_v1|program_v2` on `midigenesis analyze` and
# `midigenesis_ws import` (specs/4724-mg-4724-import-program-in-force/contracts/role-reading-v2.md). File: cause (a) of
# program_v2_check (a bass track that sets program 33 at tick 240 before its first note at 480), made by the test writer.
#   - analyze: without the flag the register note appears with today's text; with program_v2 it does not;
#   - names_v2 and any other value exit with the usage code and the contract message, on both commands;
#   - midigenesis_ws import with program_v2 succeeds; with a bad value nothing is written.
# Inputs: -DEXE=<midigenesis> -DWS=<midigenesis_ws> -DWRITER=<mg_core_tests> -DWORK=<folder>
cmake_minimum_required(VERSION 3.25)

set(failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR failures "${failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(song "${WORK}/cause_a.mid")
execute_process(COMMAND "${WRITER}" program_v2_check write_case a "${song}" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "role_reading_flag: the MIDI file was not written")
endif()
set(today "note: track 'Low line' plays one low note at a time, and no track has a bass program; it is imported as the bass")
set(refusal "--role-reading must be program_v1 or program_v2")

# analyze, default reading: today's register note
execute_process(COMMAND "${EXE}" analyze "${song}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
string(FIND "${err}" "${today}" at)
if(NOT rc EQUAL 0 OR at EQUAL -1)
    fail("analyze without the flag: exit ${rc}, expected today's register note: ${err}")
endif()
set(default_out "${out}")
# analyze, program_v1 named: the same output
execute_process(COMMAND "${EXE}" analyze --role-reading program_v1 "${song}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
string(FIND "${err}" "${today}" at)
if(NOT rc EQUAL 0 OR at EQUAL -1 OR NOT out STREQUAL default_out)
    fail("analyze --role-reading program_v1: exit ${rc}, expected the default output: ${err}")
endif()
# analyze, program_v2: the bass comes from its program; no register note
execute_process(COMMAND "${EXE}" analyze --role-reading program_v2 "${song}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
string(FIND "${err}" "plays one low note at a time" at)
if(NOT rc EQUAL 0 OR NOT at EQUAL -1)
    fail("analyze --role-reading program_v2: exit ${rc}, expected no register note: ${err}")
endif()
# analyze, refused values
foreach(bad names_v2 x)
    execute_process(COMMAND "${EXE}" analyze --role-reading ${bad} "${song}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(FIND "${err}" "${refusal}" at)
    if(NOT rc EQUAL 2 OR at EQUAL -1)
        fail("analyze --role-reading ${bad}: exit ${rc} (want 2) and the contract message: ${err}")
    endif()
endforeach()

# midigenesis_ws import with program_v2
execute_process(COMMAND "${WS}" import "${song}" --into "${WORK}/ws_v2" --role-reading program_v2 RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0 OR NOT EXISTS "${WORK}/ws_v2")
    fail("midigenesis_ws import --role-reading program_v2: exit ${rc}: ${err}")
endif()
# midigenesis_ws import refused values: nothing written
foreach(bad names_v2 x)
    execute_process(COMMAND "${WS}" import "${song}" --into "${WORK}/ws_${bad}" --role-reading ${bad} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(FIND "${err}${out}" "${refusal}" at)
    if(NOT rc EQUAL 2 OR at EQUAL -1 OR EXISTS "${WORK}/ws_${bad}")
        fail("midigenesis_ws import --role-reading ${bad}: exit ${rc} (want 2), the contract message and no folder: ${err}${out}")
    endif()
endforeach()

if(failures GREATER 0)
    message(FATAL_ERROR "role_reading_flag: ${failures} failure(s)")
endif()
message(STATUS "role_reading_flag: OK")
