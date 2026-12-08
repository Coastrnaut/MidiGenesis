# MG-752 (R6-196): helpers shared by the studio client and experiment scaffold checks (`cmake -P`). Inputs: PYTHON,
# REPO, WORK; WS (midigenesis_ws, empty when the target is not built). Builds on the MG-729 helpers (mg_op,
# mg_op_expect, mg_op_fail, mg_op_report). Each check runs short Python client scripts with `python -I` (the scripts a
# research session would write) and reads their last stdout line, a JSON summary. Offline, 0 USD; writes only below WORK.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/../wrapper/op_common.cmake")
foreach(v PYTHON REPO WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "client check: -D${v} is required")
    endif()
endforeach()
set(MG_CL_LIB "${REPO}/scripts/experiments")
set(MG_CL_SONGS "${REPO}/tests/fixtures/r6/main/songs")
set(MG_CL_MOCKS "${REPO}/tests/cli/studio/provider/fixtures")
# Each run writes to its own folder below WORK, so a run started after a timeout never shares files with processes
# the timed-out run left behind (gate CF, cli.r6_operator_authored_replay). Older run folders are removed best effort;
# a folder still in use by a leftover process stays until a later run.
file(MAKE_DIRECTORY "${WORK}")
file(GLOB _mg_cl_old_runs LIST_DIRECTORIES true "${WORK}/run-*")
foreach(_mg_cl_old IN LISTS _mg_cl_old_runs)
    file(REMOVE_RECURSE "${_mg_cl_old}")
endforeach()
string(TIMESTAMP _mg_cl_stamp "%Y%m%dT%H%M%S" UTC)
string(RANDOM LENGTH 6 ALPHABET "abcdefghijklmnopqrstuvwxyz0123456789" _mg_cl_rand)
set(WORK "${WORK}/run-${_mg_cl_stamp}-${_mg_cl_rand}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/empty.txt" "")

# mg_cl_need_ws(<name>): without midigenesis_ws the check prints its skip line and its OK line, and stops.
macro(mg_cl_need_ws name)
    if(NOT WS OR NOT EXISTS "${WS}")
        message(STATUS "skip: midigenesis_ws not built")
        message(STATUS "${name}: OK (skipped)")
        return()
    endif()
    get_filename_component(BIN "${WS}" DIRECTORY)
endmacro()

# mg_cl_py(<prefix> <script name> <script text> [args...]): writes WORK/<script name> and runs it with python -I
# (stdin empty; MG_EXPERIMENTS names scripts/experiments). Sets <prefix>_CODE and <prefix>_LAST (last stdout line);
# a non-zero exit or a `problem:` line is a failure.
function(mg_cl_py prefix name text)
    file(WRITE "${WORK}/${name}" "${text}")
    execute_process(COMMAND ${CMAKE_COMMAND} -E env "MG_EXPERIMENTS=${MG_CL_LIB}" QT_QPA_PLATFORM=offscreen
                            "${PYTHON}" -I "${WORK}/${name}" ${ARGN}
                    INPUT_FILE "${WORK}/empty.txt" RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err
                    TIMEOUT 900)
    string(REGEX MATCHALL "problem: [^\n]+" problems "${out}")
    foreach(p IN LISTS problems)
        mg_op_fail("${name}: ${p}")
    endforeach()
    if(NOT code EQUAL 0)
        mg_op_fail("${name} exited ${code}: ${err}")
    endif()
    string(STRIP "${out}" out)
    string(REGEX REPLACE ".*\n" "" last "${out}")
    set(${prefix}_CODE "${code}" PARENT_SCOPE)
    set(${prefix}_LAST "${last}" PARENT_SCOPE)
    set(MG_OP_FAILURES "${MG_OP_FAILURES}" PARENT_SCOPE)
endfunction()

# The import header of every client script: scripts/experiments on sys.path, then the client.
set(MG_CL_HEAD [=[
import json, os, shutil, sys
from pathlib import Path
sys.path.insert(0, os.environ["MG_EXPERIMENTS"])
import studio
from studio import Client, StudioError, api
problems = []
def problem(text):
    problems.append(text)
    print("problem: " + text)
def records(session_dir):
    return [json.loads(x) for x in (Path(session_dir) / "transcript.jsonl").read_text(encoding="utf-8").splitlines() if x]
]=])
