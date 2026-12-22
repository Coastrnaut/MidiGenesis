# Song and album guide driver of batch plan item 273 (MG-849); run as `cmake -P`. Starts the built product tools whose live
# catalogues the guide check reads (the part of the former scripts/song_album_guide_check.py that started processes),
# writes every output into WORK, then runs `mg_repo_check song-album-guide --root ROOT --catalogue WORK [...]`; the
# checker itself starts no process.
#   cmake -DREPO_CHECK=<mg_repo_check> -DROOT=<source dir> -DWORK=<scratch dir> -DMIDIGENESIS=<exe> -DWS=<exe>
#         -DMCP=<exe> -DWS_MCP=<exe> -DMETRIC_TOOL=<exe> [-DPROGRAM=metric_tool] [-DSELF_TEST=ON] [-DWRITE=ON]
#         [-DGUIDE=<path>] -P tests/repo_check/r6-273/song_album_driver.cmake
# Catalogue runs (each with a 120 s limit, in WORK/cwd, standard input from a file): usage texts of `midigenesis` (no
# arguments, mgl, judge, listen), `midigenesis_ws` (no arguments, album), `midigenesis_mcp --help`,
# `midigenesis_ws_mcp --help`; MCP `tools/list` over stdio (pages followed through nextCursor, at most 50) for
# `midigenesis_mcp --quiet --root WORK/mcp-root` and, after `midigenesis_ws create WORK/ws --title "guide check"`, for
# `midigenesis_ws_mcp --workspace WORK/ws --grant-propose` (the host as the guide starts it: without the grant, MG-1711
# leaves song.compose_draft and song.propose out of tools/list); `metric_tool [PROGRAM] write-docs WORK/metric-docs`;
# `midigenesis presets`.
# Each run leaves <stem>.out, <stem>.err and <stem>.rc (the exit code, or the reason it could not run).
# WRITE=ON regenerates the guide's reference block (a person runs it on purpose; never a CTest).
# Portable: execute_process and file() only; no cmd or powershell; offline (the tools are local and open no network).
cmake_minimum_required(VERSION 3.25)
foreach(var REPO_CHECK ROOT WORK MIDIGENESIS WS MCP WS_MCP METRIC_TOOL)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "song album guide driver: ${var} is required")
    endif()
endforeach()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/cwd" "${WORK}/mcp-root" "${WORK}/metric-docs")
file(WRITE "${WORK}/empty.txt" "")
set(tools_txt "midigenesis\t${MIDIGENESIS}\nmidigenesis_ws\t${WS}\nmidigenesis_mcp\t${MCP}\n")
string(APPEND tools_txt "midigenesis_ws_mcp\t${WS_MCP}\nmetric_tool\t${METRIC_TOOL}\n")
if(PROGRAM)
    string(APPEND tools_txt "program\t${PROGRAM}\n")
endif()
file(WRITE "${WORK}/tools.txt" "${tools_txt}")

set(all_found ON)
foreach(exe "${MIDIGENESIS}" "${WS}" "${MCP}" "${WS_MCP}" "${METRIC_TOOL}")
    if(NOT EXISTS "${exe}" OR IS_DIRECTORY "${exe}")
        set(all_found OFF)
    endif()
endforeach()

# Runs one catalogue step: ARGN is the command line; MG849_INPUT names the standard input file.
function(mg849_run stem)
    set(input "${WORK}/empty.txt")
    if(MG849_INPUT)
        set(input "${MG849_INPUT}")
    endif()
    execute_process(
        COMMAND ${ARGN}
        WORKING_DIRECTORY "${WORK}/cwd"
        INPUT_FILE "${input}"
        OUTPUT_FILE "${WORK}/${stem}.out"
        ERROR_FILE "${WORK}/${stem}.err"
        RESULT_VARIABLE rc
        TIMEOUT 120)
    file(WRITE "${WORK}/${stem}.rc" "${rc}\n")
    set(MG849_RC "${rc}" PARENT_SCOPE)
endfunction()

# Follows tools/list pages of one MCP server; the next request is written by the checker (mcp-request).
function(mg849_tools_list server)
    execute_process(COMMAND "${REPO_CHECK}" song-album-guide --root "${ROOT}" mcp-request
        --out "${WORK}/req-${server}-0.jsonl" RESULT_VARIABLE req_rc)
    foreach(page RANGE 0 49)
        set(MG849_INPUT "${WORK}/req-${server}-${page}.jsonl")
        mg849_run("mcp-${server}-${page}" ${ARGN})
        if(NOT MG849_RC MATCHES "^-?[0-9]+$")
            break()
        endif()
        math(EXPR next "${page} + 1")
        execute_process(COMMAND "${REPO_CHECK}" song-album-guide --root "${ROOT}" mcp-request
            --page "${WORK}/mcp-${server}-${page}.out" --err "${WORK}/mcp-${server}-${page}.err"
            --out "${WORK}/req-${server}-${next}.jsonl" RESULT_VARIABLE req_rc)
        if(NOT req_rc EQUAL 0)
            break()
        endif()
    endforeach()
endfunction()

if(all_found)
    set(i 0)
    foreach(args "" "mgl" "judge" "listen")
        mg849_run("usage-midigenesis-${i}" "${MIDIGENESIS}" ${args})
        math(EXPR i "${i} + 1")
    endforeach()
    mg849_run("usage-midigenesis_ws-0" "${WS}")
    mg849_run("usage-midigenesis_ws-1" "${WS}" album)
    mg849_run("usage-midigenesis_mcp-0" "${MCP}" --help)
    mg849_run("usage-midigenesis_ws_mcp-0" "${WS_MCP}" --help)
    mg849_tools_list(midigenesis_mcp "${MCP}" --quiet --root "${WORK}/mcp-root")
    mg849_run("ws-create" "${WS}" create "${WORK}/ws" --title "guide check")
    if(MG849_RC STREQUAL "0")
        mg849_tools_list(midigenesis_ws_mcp "${WS_MCP}" --workspace "${WORK}/ws" --grant-propose)
    endif()
    set(program_arg "")
    if(PROGRAM)
        set(program_arg "${PROGRAM}")
    endif()
    mg849_run("metric" "${METRIC_TOOL}" ${program_arg} write-docs "${WORK}/metric-docs")
    mg849_run("presets" "${MIDIGENESIS}" presets)
endif()

set(check_args --root "${ROOT}" --catalogue "${WORK}")
if(GUIDE)
    list(APPEND check_args --guide "${GUIDE}")
endif()
if(WRITE)
    list(APPEND check_args --write)
endif()
if(SELF_TEST)
    list(APPEND check_args self-test)
endif()
execute_process(COMMAND "${REPO_CHECK}" song-album-guide ${check_args} RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "song album guide driver: mg_repo_check song-album-guide exit ${rc}")
endif()
