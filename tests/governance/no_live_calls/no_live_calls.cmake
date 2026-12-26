cmake_minimum_required(VERSION 3.25)
# MG-3774: CTest governance.no_live_calls_env (judged by its exit code).
#   cmake -DCTEST=<ctest> -DBUILD_DIR=<dir> -DCONFIG=<cfg> -DREPO_CHECK=<mg_repo_check> -DWORK=<dir>
#         -DWORKFLOWS=<.github/workflows> -P no_live_calls.cmake
# 1. Writes the configured test list (`ctest --show-only=json-v1`) and runs `mg_repo_check no-live-calls` on it: every
#    test must run with MG_NO_LIVE_CALLS=1 (no exception list).
# 2. Plant: the same list plus one test without the switch; the check must fail and name it.
# 3. MG-4742 plant: a small real CTest project whose tests carry the switch and change it through
#    ENVIRONMENT_MODIFICATION; each must be named. Its test that changes another variable must not be.
# 4. MG-4742: the three workflows set the switch for every step, never to another value, and a command that starts with an
#    emptied or changed environment (env -...) sets it itself; three planted copies fail.
foreach(v CTEST BUILD_DIR REPO_CHECK WORK WORKFLOWS)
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

# 3. Written as CTest's own file, so the list has the form that CTest gives it.
set(project "${WORK}/modification")
file(MAKE_DIRECTORY "${project}")
set(changes "unset:" "set:0" "set:1" "reset:")
set(text "")
set(i 0)
foreach(change IN LISTS changes)
    math(EXPR i "${i} + 1")
    string(APPEND text "add_test(planted_${i} \"planted\")\n"
        "set_tests_properties(planted_${i} PROPERTIES ENVIRONMENT \"MG_NO_LIVE_CALLS=1\" ENVIRONMENT_MODIFICATION \"MG_NO_LIVE_CALLS=${change}\")\n")
endforeach()
string(APPEND text "add_test(allowed \"planted\")\n"
    "set_tests_properties(allowed PROPERTIES ENVIRONMENT \"MG_NO_LIVE_CALLS=1\" ENVIRONMENT_MODIFICATION \"OTHER=unset:\")\n")
file(WRITE "${project}/CTestTestfile.cmake" "${text}")
execute_process(COMMAND "${CTEST}" --show-only=json-v1 WORKING_DIRECTORY "${project}"
                OUTPUT_FILE "${project}/ctest.json" RESULT_VARIABLE rc ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "no_live_calls: ctest --show-only of the planted project failed (${rc}): ${err}")
endif()
execute_process(COMMAND "${REPO_CHECK}" no-live-calls --ctest-json "${project}/ctest.json"
                RESULT_VARIABLE prc OUTPUT_VARIABLE pout ERROR_VARIABLE perr)
if(NOT prc EQUAL 1 OR pout MATCHES "'allowed'")
    message(FATAL_ERROR "no_live_calls: planted changes through ENVIRONMENT_MODIFICATION: exit ${prc}, expected 1\n${pout}${perr}")
endif()
set(i 0)
foreach(change IN LISTS changes)
    math(EXPR i "${i} + 1")
    string(FIND "${pout}" "'planted_${i}' changes MG_NO_LIVE_CALLS through ENVIRONMENT_MODIFICATION (MG_NO_LIVE_CALLS=${change})" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "no_live_calls: the planted change '${change}' was not detected\n${pout}${perr}")
    endif()
endforeach()

# 4. `out` is empty when the text of a workflow sets the switch in its top-level env, names it nowhere else except as the first
# value of an `env -i`, and has no other `env -...`.
function(workflow_problem out text)
    string(REPLACE "\r\n" "\n" text "${text}")
    set(problem "")
    if(NOT text MATCHES "\nenv:\n(  [^\n]*\n)*  MG_NO_LIVE_CALLS: '1'\n")
        set(problem "its top-level env does not set MG_NO_LIVE_CALLS: '1'")
    else()
        string(REPLACE "MG_NO_LIVE_CALLS: '1'\n" "" rest "${text}")
        string(REPLACE "env -i MG_NO_LIVE_CALLS=1 " "" rest "${rest}")
        string(TOUPPER "${rest}" rest)
        if(rest MATCHES "MG_NO_LIVE_CALLS")
            set(problem "it names MG_NO_LIVE_CALLS with another value")
        elseif(rest MATCHES "[^A-Z0-9_]ENV[ \t]+-")
            set(problem "it starts a command with an emptied environment (env -i) without MG_NO_LIVE_CALLS=1 as its first value")
        endif()
    endif()
    set(${out} "${problem}" PARENT_SCOPE)
endfunction()
foreach(workflow windows-ci linux-ci macos-ci)
    file(READ "${WORKFLOWS}/${workflow}.yml" text)
    workflow_problem(problem "${text}")
    if(problem)
        message(FATAL_ERROR "no_live_calls: ${workflow}.yml: ${problem}")
    endif()
endforeach()
string(REPLACE "  MG_NO_LIVE_CALLS: '1'\n" "" missing "${text}")
workflow_problem(problem "${missing}")
if(NOT problem MATCHES "top-level env")
    message(FATAL_ERROR "no_live_calls: a workflow without the switch was not detected")
endif()
workflow_problem(problem "${text}\n        env:\n          MG_NO_LIVE_CALLS: '0'\n")
if(NOT problem MATCHES "another value")
    message(FATAL_ERROR "no_live_calls: a step that turns the switch off was not detected")
endif()
workflow_problem(problem "${text}\n        run: env -i PATH=/usr/bin planted\n")
if(NOT problem MATCHES "emptied environment")
    message(FATAL_ERROR "no_live_calls: a step that empties the environment was not detected")
endif()
message("no_live_calls_env: OK tests=${n} planted=1 changes=4 workflows=3 planted-workflows=3")
