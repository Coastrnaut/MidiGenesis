# MG-835 (R6-259): end-user failure paths on the command line, run as a person meets them (CTest
# cli.r6_end_user_failure_paths; judged by its exit code).
#   cmake -DCLI=<midigenesis> -DWS=<midigenesis_ws> -DEDGE=<edge dir> -DWORK=<dir> [-DPLANT=<plant>] -P end_user_cli.cmake
# 1. Each SMF edge file: `midigenesis validate` exits 0 and prints its named import warning (RP-178 area 3).
# 2. `midigenesis_ws import` of the SysEx file exits 0, prints the warning and the "not imported" line.
# 3. `midigenesis_ws info` and `history` on an empty folder exit 3 with ws.cli.not_workspace, leave the folder empty,
#    and `create` then succeeds (RP-178 F8 read-only commands; compose on an empty folder, F8-01, is still open).
# Harness plants (the product is never changed): warn:<file stem> drops the warning line from that validate output,
# import drops it from the import output, code:<info|history> replaces the observed exit code with 1, leftover writes a
# file into the folder after `info` (as if the command had left one behind).
cmake_minimum_required(VERSION 3.25)
foreach(v CLI WS EDGE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "end_user_cli: ${v} is required")
    endif()
endforeach()
if(NOT DEFINED PLANT)
    set(PLANT "")
endif()
set(failures 0)
macro(fail text)
    message("FAIL ${text}")
    math(EXPR failures "${failures} + 1")
endmacro()
function(drop_lines var regex)
    string(REGEX REPLACE "[^\n]*${regex}[^\n]*\n?" "" s "${${var}}")
    set(${var} "${s}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# 1. validate each edge file
set(EDGE_CASES sysex import.sysex_dropped lyric_meta import.meta_unsupported unmatched_note_off import.unmatched_note_off
    dangling_note_on import.dangling_note_on zero_tempo import.bad_tempo)
set(n_edge 0)
while(EDGE_CASES)
    list(POP_FRONT EDGE_CASES stem warning)
    math(EXPR n_edge "${n_edge} + 1")
    execute_process(COMMAND "${CLI}" validate "${EDGE}/${stem}.mid" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(all "${out}${err}")
    if(PLANT STREQUAL "warn:${stem}")
        drop_lines(all "${warning}")
    endif()
    if(NOT rc EQUAL 0)
        fail("validate ${stem}.mid: exit ${rc}, expected 0\n${all}")
    elseif(NOT all MATCHES "warning [[]${warning}[]]")
        fail("validate ${stem}.mid: no '${warning}' warning\n${all}")
    endif()
endwhile()

# 2. import of the SysEx file into a new workspace
execute_process(COMMAND "${WS}" import "${EDGE}/sysex.mid" --into "${WORK}/imported" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
set(all "${out}${err}")
if(PLANT STREQUAL "import")
    drop_lines(all "import[.]sysex_dropped")
endif()
if(NOT rc EQUAL 0)
    fail("ws import sysex.mid: exit ${rc}, expected 0\n${all}")
elseif(NOT all MATCHES "warning: import[.]sysex_dropped x1" OR NOT all MATCHES "not imported: midi[.]sysex")
    fail("ws import sysex.mid: the SysEx warning or the not-imported line is missing\n${all}")
endif()

# 3. read-only workspace commands on an empty folder
set(empty "${WORK}/empty")
file(MAKE_DIRECTORY "${empty}")
foreach(cmd info history)
    execute_process(COMMAND "${WS}" ${cmd} "${empty}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(PLANT STREQUAL "code:${cmd}")
        set(rc 1)
    endif()
    if(PLANT STREQUAL "leftover" AND cmd STREQUAL "info")
        file(WRITE "${empty}/workspace.lock" "planted\n")
    endif()
    if(NOT rc EQUAL 3)
        fail("ws ${cmd} on an empty folder: exit ${rc}, expected 3\n${out}${err}")
    elseif(NOT "${out}${err}" MATCHES "ws[.]cli[.]not_workspace")
        fail("ws ${cmd} on an empty folder: no ws.cli.not_workspace\n${out}${err}")
    endif()
    file(GLOB left LIST_DIRECTORIES true "${empty}/*")
    if(left)
        fail("ws ${cmd} on an empty folder left files behind: ${left}")
    endif()
endforeach()
execute_process(COMMAND "${WS}" create "${empty}" --title "After refusal" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    fail("ws create after the refusals: exit ${rc}, expected 0\n${out}${err}")
endif()

if(failures GREATER 0)
    message(FATAL_ERROR "r6_end_user_failure_paths: ${failures} failure(s)")
endif()
message("r6_end_user_failure_paths: OK edge=${n_edge} import=1 empty_folder=2")
