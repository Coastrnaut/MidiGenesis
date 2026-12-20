cmake_minimum_required(VERSION 3.25)
# MG-3774: CTest governance.no_live_calls_env (judged by its exit code).
#   cmake -DCTEST=<ctest> -DBUILD_DIR=<dir> -DCONFIG=<cfg> -DREPO_CHECK=<mg_repo_check> -DWORK=<dir> -P no_live_calls.cmake
# 1. Writes the configured test list (`ctest --show-only=json-v1`) and runs `mg_repo_check no-live-calls` on it: every
#    test must run with MG_NO_LIVE_CALLS=1 (no exception list).
# 2. Plant: the same list plus one test without the switch; the check must fail and name it.
foreach(v CTEST BUILD_DIR REPO_CHECK WORK)
    if(NOT ${v})
        message(FATAL_ERROR "no_live_calls: ${v} is required")
    endif()
endforeach()
file(MAKE_DIRECTORY "${WORK}")
set(config_args "")
if(CONFIG)
    set(config_args -C "${CONFIG}")
endif()
execute_process(COMMAND "${CTEST}" ${config_args} --show-only=json-v1 WORKING_DIRECTORY "${BUILD_DIR}"
                OUTPUT_FILE "${WORK}/ctest.json" RESULT_VARIABLE rc ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "no_live_calls: ctest --show-only failed (${rc}): ${err}")
endif()
file(READ "${WORK}/ctest.json" list_json)
string(JSON n LENGTH "${list_json}" tests)
if(n LESS 1)
    message(FATAL_ERROR "no_live_calls: the configured suite lists no tests (configuration '${CONFIG}')")
endif()

execute_process(COMMAND "${REPO_CHECK}" no-live-calls --ctest-json "${WORK}/ctest.json" RESULT_VARIABLE rc
                OUTPUT_VARIABLE out ERROR_VARIABLE eout)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "no_live_calls: mg_repo_check no-live-calls exited with ${rc}\n${out}${eout}")
endif()

set(planted [=[{"name": "governance.planted_unguarded", "command": ["C:/planted/planted_tool.exe"],
  "properties": [{"name": "ENVIRONMENT", "value": ["PATH=C:/planted"]}]}]=])
string(JSON plant_json SET "${list_json}" tests ${n} "${planted}")
file(WRITE "${WORK}/ctest-planted.json" "${plant_json}")
execute_process(COMMAND "${REPO_CHECK}" no-live-calls --ctest-json "${WORK}/ctest-planted.json"
                RESULT_VARIABLE prc OUTPUT_VARIABLE pout ERROR_VARIABLE perr)
if(NOT prc EQUAL 1 OR NOT pout MATCHES "governance[.]planted_unguarded' runs without MG_NO_LIVE_CALLS=1")
    message(FATAL_ERROR "no_live_calls: the planted unguarded test was not detected (exit ${prc})\n${pout}${perr}")
endif()
message("no_live_calls_env: OK tests=${n} planted=1")
