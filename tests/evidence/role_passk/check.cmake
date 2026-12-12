# evidence.r8_role_passk (MG-1274, US1): role-passk on planted records gives the hand-computed per-role report
# (fixtures/expected-k3.json) byte for byte. Planted failures: a report that pools pass^k across roles, or that puts
# pass@k (any of k) in the pass^k field, differs from the output and would fail this test.
#   cmake -DEXE=<mg_evidence> -DSRC=<tests/evidence/role_passk> -DWORK=<dir> -P check.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(F "${SRC}/fixtures")
set(failures "")

execute_process(COMMAND "${EXE}" role-passk --records "${F}/three-roles.jsonl" --k 3 --out "${WORK}/k3.json" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
if(NOT rc STREQUAL "0" OR NOT EXISTS "${WORK}/k3.json")
    list(APPEND failures "three-roles: exit ${rc}: ${o}${e}")
else()
    file(READ "${WORK}/k3.json" got)
    file(READ "${F}/expected-k3.json" want)
    string(REPLACE "\r" "" want "${want}")
    if(NOT got STREQUAL want)
        list(APPEND failures "three-roles: report differs from expected-k3.json:\n${got}")
    endif()
    # Planted wrong reports built from the expected one: pooled pass^k over all 4 tasks of all roles
    # ((1 + 0 + 0.25 + 1) / 4 = 0.5625) in every role, and pass@k copied into pass^k.
    set(pooled "${want}")
    set(anyk "${want}")
    foreach(i 0 1 2)
        string(JSON pooled SET "${pooled}" roles ${i} pass_k "0.5625")
        string(JSON pak GET "${want}" roles ${i} pass_at_k)
        string(JSON anyk SET "${anyk}" roles ${i} pass_k "${pak}")
    endforeach()
    foreach(planted pooled anyk)
        string(JSON same EQUAL "${got}" "${${planted}}")
        if(same)
            list(APPEND failures "three-roles: output equals the planted ${planted} report")
        endif()
    endforeach()
    string(JSON calls GET "${got}" provider_calls)
    if(NOT calls STREQUAL "0")
        list(APPEND failures "three-roles: provider_calls is ${calls}, not 0")
    endif()
endif()

# Empty file: a report with no roles.
execute_process(COMMAND "${EXE}" role-passk --records "${F}/empty.jsonl" --k 2 --out "${WORK}/empty.json" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
if(NOT rc STREQUAL "0")
    list(APPEND failures "empty: exit ${rc}: ${o}${e}")
else()
    file(READ "${WORK}/empty.json" got)
    string(JSON n LENGTH "${got}" roles)
    string(JSON recs GET "${got}" records)
    if(NOT n STREQUAL "0" OR NOT recs STREQUAL "0")
        list(APPEND failures "empty: want no roles and 0 records: ${got}")
    endif()
endif()

# k larger than every task: no task included, pass^k and pass@k null, rejection rate still computed.
execute_process(COMMAND "${EXE}" role-passk --records "${F}/three-roles.jsonl" --k 5 --out "${WORK}/k5.json" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
if(NOT rc STREQUAL "0")
    list(APPEND failures "k5: exit ${rc}: ${o}${e}")
else()
    file(READ "${WORK}/k5.json" got)
    string(JSON t GET "${got}" roles 0 tasks)
    string(JSON x GET "${got}" roles 0 tasks_excluded)
    string(JSON pk TYPE "${got}" roles 0 pass_k)
    string(JSON rr GET "${got}" roles 0 rejection_rate)
    if(NOT t STREQUAL "0" OR NOT x STREQUAL "2" OR NOT pk STREQUAL "NULL" OR NOT rr STREQUAL "0.25")
        list(APPEND failures "k5: bass want tasks 0, excluded 2, pass_k null, rate 0.25: ${got}")
    endif()
endif()

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "r8_role_passk: FAIL\n  ${f}")
endif()
message(STATUS "r8_role_passk: OK")
