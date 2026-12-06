# MG-835 (R6-259, RP-178 L7-04): CTest governance.r6_test_honesty (judged by its exit code).
#   cmake -DCTEST=<ctest> -DBUILD_DIR=<dir> -DCONFIG=<cfg> -DREPO_CHECK=<mg_repo_check> -DROOT=<repo> -DWORK=<dir>
#         -P test_honesty.cmake
# 1. Writes the configured test list (`ctest --show-only=json-v1`) and runs `mg_repo_check test-honesty` on it: every
#    pass-pattern test needs a reason in tests/r6/end_user_paths/honesty-reasons.json.
# 2. Plant: the same list plus one test of an unlisted program with a pass pattern; the check must fail and name it.
cmake_minimum_required(VERSION 3.25)
foreach(v CTEST BUILD_DIR REPO_CHECK ROOT WORK)
    if(NOT ${v})
        message(FATAL_ERROR "test_honesty: ${v} is required")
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
    message(FATAL_ERROR "test_honesty: ctest --show-only failed (${rc}): ${err}")
endif()
file(READ "${WORK}/ctest.json" list_json)
string(JSON n LENGTH "${list_json}" tests)
if(n LESS 1)
    message(FATAL_ERROR "test_honesty: the configured suite lists no tests (configuration '${CONFIG}')")
endif()

execute_process(COMMAND "${REPO_CHECK}" test-honesty --root "${ROOT}" --ctest-json "${WORK}/ctest.json" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "test_honesty: mg_repo_check test-honesty exited with ${rc}")
endif()

set(planted [=[{"name": "governance.r6_planted_honesty", "command": ["C:/planted/planted_tool.exe"],
  "properties": [{"name": "PASS_REGULAR_EXPRESSION", "value": ["OK"]}]}]=])
string(JSON plant_json SET "${list_json}" tests ${n} "${planted}")
file(WRITE "${WORK}/ctest-planted.json" "${plant_json}")
execute_process(COMMAND "${REPO_CHECK}" test-honesty --root "${ROOT}" --ctest-json "${WORK}/ctest-planted.json"
                RESULT_VARIABLE prc OUTPUT_VARIABLE pout ERROR_VARIABLE perr)
if(NOT prc EQUAL 1 OR NOT pout MATCHES "governance[.]r6_planted_honesty' [(]program 'planted_tool[.]exe'[)]")
    message(FATAL_ERROR "test_honesty: the planted unlisted test was not detected (exit ${prc})\n${pout}${perr}")
endif()
message("r6_test_honesty: OK tests=${n} planted=1")
