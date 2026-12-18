# MG-3694: driver of the interface index. Captures the chart CLI/MCP parity map (MG-3634) from its own program into
# WORK, then runs `mg_repo_check interface-index`, which reads files only.
#   cmake -DRUNNER=<mg_core_tests> -DRC_EXE=<mg_repo_check> -DROOT=<repo> -DWORK=<dir> [-DMODE=check|write|selftest]
#         -P tests/governance/interface_index/interface_index.cmake
# MODE check (default; governance.interface_index) regenerates in memory and compares with
# tests/resources/generated/reference/interfaces/interface-index.json; write rewrites it; selftest runs the planted
# cases (governance.interface_index_selftest). Portable: execute_process only. Offline: local programs only.
cmake_minimum_required(VERSION 3.25)
if(NOT DEFINED MODE OR MODE STREQUAL "")
    set(MODE check)
endif()
foreach(v RC_EXE ROOT)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "interface_index.cmake: -D${v}=... is required")
    endif()
endforeach()
if(MODE STREQUAL "selftest")
    execute_process(COMMAND "${RC_EXE}" interface-index --root "${ROOT}" --self-test
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
    message("${out}${err}")
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "mg_repo_check interface-index --self-test exited ${rc}")
    endif()
    return()
endif()
foreach(v RUNNER WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "interface_index.cmake: -D${v}=... is required")
    endif()
endforeach()
set(extra "")
if(MODE STREQUAL "write")
    set(extra --write)
elseif(NOT MODE STREQUAL "check")
    message(FATAL_ERROR "interface_index.cmake: MODE must be check, write or selftest (got ${MODE})")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${RUNNER}" chart_cli_parity_check --print-json "${WORK}/chart-parity.json"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "chart_cli_parity_check --print-json exited ${rc}: ${out}${err}")
endif()
execute_process(COMMAND "${RC_EXE}" interface-index --root "${ROOT}" --inputs "${WORK}" ${extra}
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "mg_repo_check interface-index exited ${rc}")
endif()
