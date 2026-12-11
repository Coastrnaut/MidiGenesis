# governance.r8_run_honesty (MG-1004, R8F03-AC06): planted runners (exit before any assertion, misleading OK, pass
# on a retry, honest) run with `cmake -P`; each captured log goes through `mg_repo_check run-honesty`; the three
# dishonest runners are refused with their finding and the honest one is accepted. Every refusal is kept as a failure
# record <WORK>/<case>/failure.txt (the log and the validator output), left in place after the run.
#   -DREPO_CHECK=<mg_repo_check> -DREPO=<repository> -DWORK=<scratch dir>
cmake_minimum_required(VERSION 3.28)
foreach(v REPO_CHECK REPO WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "run_honesty.cmake: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
set(RUNNERS "${REPO}/tests/governance/repo_structure/honesty_runners")
set(n 0)
set(failed 0)

# _honesty_case(runner expected_exit expected_text)
function(_honesty_case runner want_rc want)
    set(dir "${WORK}/${runner}")
    file(MAKE_DIRECTORY "${dir}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -P "${RUNNERS}/${runner}.cmake"
        RESULT_VARIABLE run_rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    file(WRITE "${dir}/run.log" "${o}${e}")
    execute_process(COMMAND "${REPO_CHECK}" run-honesty --root "${REPO}" --log "${dir}/run.log"
                            --last "\\.cmake: all [0-9]+ cases ok$"
        RESULT_VARIABLE rc OUTPUT_VARIABLE vo ERROR_VARIABLE ve TIMEOUT 120)
    string(REPLACE "\r\n" "\n" v "${vo}${ve}")
    if(NOT rc EQUAL 0)
        file(WRITE "${dir}/failure.txt" "runner ${runner} (exit ${run_rc})\n--- log ---\n${o}${e}--- run-honesty (exit ${rc}) ---\n${v}")
    endif()
    string(FIND "${v}" "${want}" pos)
    math(EXPR k "${n} + 1")
    set(n ${k} PARENT_SCOPE)
    if(rc EQUAL want_rc AND NOT pos EQUAL -1)
        message("-- ok   ${runner}: ${want} (exit ${rc})")
    else()
        math(EXPR f "${failed} + 1")
        set(failed ${f} PARENT_SCOPE)
        message("-- FAIL ${runner}: want '${want}' exit ${want_rc}; got exit ${rc}:\n${v}")
    endif()
endfunction()

_honesty_case(early_exit 1 "NO-ASSERTIONS")
_honesty_case(misleading_ok 1 "MISSING-LAST-CHECK (last line: OK)")
_honesty_case(retry_pass 1 "RETRY-PASS (attempt 2 recorded)")
_honesty_case(honest 0 "run-honesty: OK (2 case lines)")

# the refusals leave failure records; the honest run leaves none
set(records 0)
foreach(r early_exit misleading_ok retry_pass)
    if(EXISTS "${WORK}/${r}/failure.txt")
        math(EXPR records "${records} + 1")
    endif()
endforeach()
math(EXPR n "${n} + 1")
if(records EQUAL 3 AND NOT EXISTS "${WORK}/honest/failure.txt")
    message("-- ok   failure records kept for the 3 refusals, none for the honest run")
else()
    math(EXPR failed "${failed} + 1")
    message("-- FAIL failure records: ${records} of 3")
endif()

if(failed GREATER 0)
    message(FATAL_ERROR "run_honesty.cmake: ${failed} of ${n} cases failed")
endif()
message("run_honesty.cmake: all ${n} cases ok")
