# MG-2700 cli.studio_theory_commands (cmake -P, offline): every song-reading `studio theory` command on its own, once with
# a good call and once with a refused one. The command list comes from the program, so a new command without a case fails.
# The `theory fixtures` commands have their own tests (cli.r7_theory_fixtures*).
# Inputs: -DWS=<midigenesis_ws> -DSONG=<song.mgl>
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/theory_cli_common.cmake")

# case(<command> <path of the schema in the result> <schema of the good result> <error code of the refused call> <refused arguments...>)
set(_covered "")
macro(case name path schema code)
    list(APPEND _covered "${name}")
    string(REPLACE " " ";" _words "${name}")
    run_studio(_out _rc ${_words} --input "${SONG}" --json)
    string(JSON _got ERROR_VARIABLE _e GET "${_out}" result ${path})
    if(NOT _rc EQUAL 0 OR NOT _got STREQUAL "${schema}")
        fail("${name}: exit ${_rc}, schema '${_got}'")
    endif()
    check_error("${name} refused" 2 ${code} ${_words} ${ARGN} --json)
endmacro()
case("theory check" schema mg.studio.theory_check/1 studio.usage.rules --input "${SONG}" --rules vl.no_such_rule)
case("theory key" schema mg.studio.theory_key/1 key.unknown_option --input "${SONG}" --mode no_such_mode)
case("theory export-notes" "notes;schema" mg.theory.notes/1 studio.usage.song)
case("theory harmony-notes" schema mg.studio.harmony_notes/1 studio.usage.song)  # MG-3320, merged in batch K

# The program prints its command list, as "  NAME  - summary" lines, when it is started without a command.
execute_process(COMMAND "${WS}" studio OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
string(REGEX MATCHALL "\n  theory [a-z -]*  - " _names "${_o}${_e}")
list(REMOVE_DUPLICATES _names)
list(LENGTH _names _count)
if(_count LESS 3)
    fail("the command list names ${_count} theory commands, expected at least 3")
endif()
foreach(_entry IN LISTS _names)
    string(REGEX REPLACE "^\n  |  - $" "" _name "${_entry}")
    if(_name MATCHES "^theory fixtures")
        continue()
    endif()
    if(NOT _name IN_LIST _covered)
        fail("the command '${_name}' has no case here")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "studio_theory_commands: ${_failures} failure(s)")
endif()
message(STATUS "studio_theory_commands: OK (${_count} commands listed)")
