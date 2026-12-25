cmake_minimum_required(VERSION 3.25)
# backlog.cap_0054.ac01_check_paid_arm_d_registration (MG-1340, CAP-0054): mg_evidence arm-registration check on planted
# registration and dry-run pairs only (fixtures/, not a real run, no provider, no network). `match` and `rounding-ok` are
# accepted; every planted fault is refused with its named code (a k-1 dry run names P004, found 9, expected 10); malformed
# inputs exit 3; the inputs stay byte-identical; the check's source starts no program and opens no network (SC-004).
#   cmake -DEXE=<mg_evidence> -DSRC=<tests/evidence/arm_registration> -DTOOLSRC=<tools/evidence> -DWORK=<dir> -P check.cmake
if(NOT EXE OR NOT SRC OR NOT TOOLSRC OR NOT WORK)
    message(FATAL_ERROR "usage: cmake -DEXE=... -DSRC=... -DTOOLSRC=... -DWORK=... -P check.cmake")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(F "${SRC}/fixtures")
set(failures "")

file(GLOB inputs "${F}/*.json")
set(before "")
foreach(f IN LISTS inputs)
    file(SHA256 "${f}" h)
    list(APPEND before "${h}")
endforeach()

# Runs one pair; sets rc, json (stdout+stderr of --json) and report (the --out file, empty when absent).
function(check_pair name)
    file(REMOVE "${WORK}/${name}.report.json")
    execute_process(COMMAND "${EXE}" arm-registration check --registration "${F}/${name}.registration.json"
                            --dry-run "${F}/${name}.dry-run.json" --out "${WORK}/${name}.report.json" --json
                    RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    set(rc "${r}" PARENT_SCOPE)
    set(json "${o}${e}" PARENT_SCOPE)
    set(rep "")
    if(EXISTS "${WORK}/${name}.report.json")
        file(READ "${WORK}/${name}.report.json" rep)
    endif()
    set(report "${rep}" PARENT_SCOPE)
endfunction()

foreach(name match rounding-ok)
    check_pair(${name})
    string(JSON verdict ERROR_VARIABLE err GET "${report}" verdict)
    string(JSON nreasons ERROR_VARIABLE err2 LENGTH "${report}" reasons)
    if(NOT rc STREQUAL "0" OR err OR NOT verdict STREQUAL "accepted" OR NOT nreasons STREQUAL "0")
        list(APPEND failures "${name}: want exit 0 and accepted: exit ${rc} ${json}")
    endif()
endforeach()
string(JSON perP004 ERROR_VARIABLE err GET "${report}" per_brief P004)
if(err OR NOT perP004 STREQUAL "10")
    list(APPEND failures "rounding-ok: per_brief P004 is '${perP004}', want 10")
endif()

# Each planted fault, refused with exactly its code first.
foreach(pair "k-minus-1:plan_count" "seed-repeat:seed_repeat" "other-arm:arm" "unregistered-brief:brief_unregistered"
             "repairs-1:repairs" "model-differs:model" "effort-differs:model" "mock:mock" "sent-1:not_dry" "verdict-refused:verdict"
             "not-bench:command" "sum-off:budget_sum" "registered-differs:budget_registration" "over-cap:budget_cap")
    string(REPLACE ":" ";" pair "${pair}")
    list(GET pair 0 name)
    list(GET pair 1 rule)
    check_pair(${name})
    string(JSON verdict ERROR_VARIABLE err GET "${report}" verdict)
    string(JSON code ERROR_VARIABLE err2 GET "${report}" reasons 0 code)
    string(JSON n ERROR_VARIABLE err3 LENGTH "${report}" reasons)
    if(NOT rc STREQUAL "7" OR err OR err2 OR NOT verdict STREQUAL "refused"
       OR NOT code STREQUAL "evidence.arm_registration.${rule}" OR NOT n STREQUAL "1")
        list(APPEND failures "${name}: want exit 7 with the single reason evidence.arm_registration.${rule}: exit ${rc} ${report}${json}")
    endif()
    if(name STREQUAL "k-minus-1")
        string(JSON brief ERROR_VARIABLE e1 GET "${report}" reasons 0 brief)
        string(JSON found ERROR_VARIABLE e2 GET "${report}" reasons 0 found)
        string(JSON expected ERROR_VARIABLE e3 GET "${report}" reasons 0 expected)
        if(NOT brief STREQUAL "P004" OR NOT found STREQUAL "9" OR NOT expected STREQUAL "10")
            list(APPEND failures "k-minus-1: want P004 found 9 expected 10: ${report}")
        endif()
    endif()
endforeach()

# Two planted faults (a mock dry run with another effort): both reasons in one report, in the text form too (FR-003).
check_pair(two-faults)
string(JSON n ERROR_VARIABLE err LENGTH "${report}" reasons)
string(JSON code0 ERROR_VARIABLE err2 GET "${report}" reasons 0 code)
string(JSON code1 ERROR_VARIABLE err3 GET "${report}" reasons 1 code)
if(NOT rc STREQUAL "7" OR NOT n STREQUAL "2" OR NOT code0 STREQUAL "evidence.arm_registration.mock"
   OR NOT code1 STREQUAL "evidence.arm_registration.model")
    list(APPEND failures "two-faults: want exit 7 with the two reasons mock and model: exit ${rc} ${report}${json}")
endif()
execute_process(COMMAND "${EXE}" arm-registration check --registration "${F}/two-faults.registration.json"
                        --dry-run "${F}/two-faults.dry-run.json" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
if(NOT rc STREQUAL "7" OR NOT "${o}${e}" MATCHES "evidence.arm_registration.mock, evidence.arm_registration.model")
    list(APPEND failures "two-faults text: want exit 7 naming both codes on the first line: ${rc} ${o}${e}")
endif()

# Malformed inputs: exit 3, no report.
foreach(name dup-brief k-0 no-cells wrong-schema)
    check_pair(${name})
    if(NOT rc STREQUAL "3" OR NOT json MATCHES "evidence.arm_registration.malformed" OR NOT report STREQUAL "")
        list(APPEND failures "${name}: want exit 3 evidence.arm_registration.malformed and no report: exit ${rc} ${json}")
    endif()
endforeach()
execute_process(COMMAND "${EXE}" arm-registration check --registration "${F}/match.registration.json" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
if(NOT rc STREQUAL "2")
    list(APPEND failures "no --dry-run: want exit 2: ${rc} ${o}${e}")
endif()
execute_process(COMMAND "${EXE}" arm-registration check --registration "${WORK}/absent.json"
                        --dry-run "${F}/match.dry-run.json" --json RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
if(NOT rc STREQUAL "3" OR NOT "${o}${e}" MATCHES "evidence.io.read")
    list(APPEND failures "unreadable registration: want exit 3 evidence.io.read: ${rc} ${o}${e}")
endif()

# Text form.
execute_process(COMMAND "${EXE}" arm-registration check --registration "${F}/match.registration.json"
                        --dry-run "${F}/match.dry-run.json" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
if(NOT rc STREQUAL "0" OR NOT o MATCHES "^arm registration accepted: 6 briefs x 10 plans, worst 11.2188 USD, cap 12")
    list(APPEND failures "text accepted: ${rc} ${o}${e}")
endif()

# The inputs are unchanged.
set(after "")
foreach(f IN LISTS inputs)
    file(SHA256 "${f}" h)
    list(APPEND after "${h}")
endforeach()
if(NOT before STREQUAL after)
    list(APPEND failures "a fixture changed during the run")
endif()

# SC-004: the check starts no program and opens no network.
file(READ "${TOOLSRC}/arm_registration.cpp" src)
foreach(banned "proc.h" "QNetwork" "winsock" "<curl" "launch(" "std::system(" "getenv(")
    string(FIND "${src}" "${banned}" at)
    if(NOT at EQUAL -1)
        list(APPEND failures "arm_registration.cpp names ${banned}")
    endif()
endforeach()

list(FILTER failures EXCLUDE REGEX "^$")
if(failures)
    list(JOIN failures "\n  " msg)
    message(FATAL_ERROR "arm registration FAILED:\n  ${msg}")
endif()
message(STATUS "arm registration: OK")
