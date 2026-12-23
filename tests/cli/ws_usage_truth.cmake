# MG-4283: the help of midigenesis_ws and midigenesis_ws_mcp says what the programs do. Real programs, no network.
# cmake -DWS=... -DWS_MCP=... -DWORK=... -P ws_usage_truth.cmake
cmake_minimum_required(VERSION 3.25)
set(FAILS 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR FAILS "${FAILS} + 1")
endmacro()
function(help_of program var)
    execute_process(COMMAND "${program}" --help OUTPUT_VARIABLE out ERROR_VARIABLE err)
    set(text "${out}${err}")
    # One line of words: a sentence may break anywhere in the help.
    string(REGEX REPLACE "[ \n\r]+" " " text "${text}")
    set(${var} "${text}" PARENT_SCOPE)
endfunction()
macro(expect text part)
    string(FIND "${text}" "${part}" _at)
    if(_at EQUAL -1)
        fail("the help lacks '${part}'")
    endif()
endmacro()

help_of("${WS}" ws)
if(ws MATCHES "\\(offline")
    fail("the help of midigenesis_ws says that the whole program is offline")
endif()
expect("${ws}" "factory can start Claude Code")
expect("${ws}" "studio critique run and studio critique s5a can ask a model server on this computer")
expect("${ws}" "9 time limit reached (compose --time-limit)")

# Every song tool that the server offers with both grants is named in its help.
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${WS}" create "${WORK}/song" --title "Help" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "ws_usage_truth: no song: ${out}${err}")
endif()
file(WRITE "${WORK}/calls.jsonl"
    "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{},\"clientInfo\":{\"name\":\"t\",\"version\":\"1\"}}}\n"
    "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n"
    "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}\n")
execute_process(COMMAND "${WS_MCP}" --workspace "${WORK}/song" --grant-propose --grant-merge main
    INPUT_FILE "${WORK}/calls.jsonl" OUTPUT_VARIABLE tools ERROR_VARIABLE err TIMEOUT 120)
string(REGEX MATCHALL "\"name\":\"song\\.[a-z_]+\"" named "${tools}")
list(LENGTH named count)
if(count LESS 8)
    fail("the server lists ${count} song tools, expected 8 or more: ${err}")
endif()
help_of("${WS_MCP}" mcp)
foreach(entry IN LISTS named)
    string(REGEX REPLACE "^\"name\":\"(.*)\"$" "\\1" tool "${entry}")
    expect("${mcp}" "${tool}")
endforeach()
expect("${mcp}" "The general music tools are offered too")
expect("${mcp}" "the assistant then changes BRANCH without asking you again, also with proposals that you have not seen, and the history names you as the author. Do not give it for main.")

# The help of a batch of songs says what a rerun costs and what the cap counts.
execute_process(COMMAND "${WS}" factory OUTPUT_VARIABLE out ERROR_VARIABLE err)
string(REGEX REPLACE "[ \n\r]+" " " factory "${out}${err}")
expect("${factory}" "each song is sent once")
expect("${factory}" "a song that you rerun is sent again with the same text and is paid again")
expect("${factory}" "--cap-cells counts the sends of this start only")

if(FAILS GREATER 0)
    message(FATAL_ERROR "ws_usage_truth: ${FAILS} failure(s)")
endif()
message(STATUS "ws_usage_truth: OK")
