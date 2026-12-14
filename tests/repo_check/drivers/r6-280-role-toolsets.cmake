# CTest driver of core.role_toolsets_doc (MG-862, plan item 280); run as `cmake -P`.
# Inputs: MG_RC_EXE (mg_repo_check), MG_RC_ROOT (source dir), MG_RC_TOOL (mg_core_tests), MG_RC_WORK (scratch dir).
# Runs `mg_core_tests role_tool_use_check --json` (the core role tool table), saves its output and passes it to
# `mg_repo_check role-toolsets-doc check --table <file>`; mg_repo_check itself starts no process. Portable:
# execute_process only; no cmd or powershell.
cmake_minimum_required(VERSION 3.25)
foreach(v MG_RC_EXE MG_RC_ROOT MG_RC_TOOL MG_RC_WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r6-280-role-toolsets.cmake: ${v} is required")
    endif()
endforeach()
file(MAKE_DIRECTORY "${MG_RC_WORK}")
set(table "${MG_RC_WORK}/role-tool-table.json")
execute_process(
    COMMAND "${MG_RC_TOOL}" role_tool_use_check --json
    OUTPUT_FILE "${table}"
    ERROR_VARIABLE tool_err
    RESULT_VARIABLE tool_rc
    TIMEOUT 120)
if(NOT tool_rc EQUAL 0)
    message("${tool_err}")
    message(FATAL_ERROR "role toolsets doc: ${MG_RC_TOOL} --json exited ${tool_rc}")
endif()
execute_process(
    COMMAND "${MG_RC_EXE}" role-toolsets-doc check --root "${MG_RC_ROOT}" --table "${table}"
    RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "mg_repo_check role-toolsets-doc exited with ${rc}")
endif()
