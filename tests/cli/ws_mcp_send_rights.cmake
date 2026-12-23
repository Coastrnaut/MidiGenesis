# MG-4036 cli.ws_mcp_send_rights: the workspace MCP host serves a song imported from a MIDI file only when the person
# confirms they may send it (--send-rights-confirmed); the person's own song starts as before (cmake -P, offline, no
# network, 0 USD). Cases:
#  - imported, no flag: exit 2, send.rights_unconfirmed on stderr, nothing on stdout (no initialize answer);
#  - imported, with the flag: answers initialize, and the confirmation line goes to stderr;
#  - own song, no flag: answers initialize (the refusal is about the import, not the flag);
#  - planted: a host that skipped the check would answer initialize in the first case; caught when it does not.
# Inputs: -DWS= -DMCP= -DMID= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_init "${WORK}/initialize.jsonl")
file(WRITE "${_init}" "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{},\"clientInfo\":{\"name\":\"t\",\"version\":\"1\"}}}\n")

execute_process(COMMAND "${WS}" import "${MID}" --into "${WORK}/imported" --json RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    fail("import the MIDI file: ${_rc} ${_out} ${_err}")
endif()
execute_process(COMMAND "${WS}" create "${WORK}/own" --title "Own song" --json RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    fail("create the own song: ${_rc} ${_out} ${_err}")
endif()

function(serve dir out_prefix)
    execute_process(COMMAND "${MCP}" --workspace "${dir}" ${ARGN} INPUT_FILE "${_init}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out
                    ERROR_VARIABLE _err TIMEOUT 120)
    set(${out_prefix}_rc "${_rc}" PARENT_SCOPE)
    set(${out_prefix}_out "${_out}" PARENT_SCOPE)
    set(${out_prefix}_err "${_err}" PARENT_SCOPE)
endfunction()

serve("${WORK}/imported" a)
if(NOT a_rc EQUAL 2 OR NOT a_err MATCHES "send\\.rights_unconfirmed" OR a_out MATCHES "protocolVersion")
    fail("imported, no flag: expected exit 2 with send.rights_unconfirmed and no answer, got ${a_rc}: ${a_out} ${a_err}")
endif()
if(a_out MATCHES "protocolVersion")
    message(STATUS "planted fault (the host check skipped): MISSED")
else()
    message(STATUS "planted fault (the host check skipped): caught")
endif()

serve("${WORK}/imported" b --send-rights-confirmed)
if(NOT b_rc EQUAL 0 OR NOT b_out MATCHES "protocolVersion" OR NOT b_err MATCHES "send-rights: .*smf-import")
    fail("imported, with the flag: expected an initialize answer and the confirmation line, got ${b_rc}: ${b_out} ${b_err}")
endif()

serve("${WORK}/own" c)
if(NOT c_rc EQUAL 0 OR NOT c_out MATCHES "protocolVersion" OR c_err MATCHES "send-rights")
    fail("own song, no flag: expected an initialize answer and no confirmation, got ${c_rc}: ${c_out} ${c_err}")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "ws_mcp_send_rights: ${_failures} failure(s)")
endif()
message(STATUS "ws_mcp_send_rights: OK")
