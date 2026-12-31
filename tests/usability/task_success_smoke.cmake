# MG-552 smoke driver: one counts-only run of the required journeys into OUT, the checker on the report, then the
# refusal of an existing report (exit 3). The checker is `mg_repo_check task-success` (MG-846). Scripted automation of the UI; not a usability result.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
file(REMOVE "${OUT}")
string(REPLACE "," ";" _req "${REQUIRE}")
execute_process(COMMAND "${EXE}" ${PROGRAM} --plan "${PLAN}" --out "${OUT}" --runs 1 --counts-only --journeys "${REQUIRE}" --timeout-s 600
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "task_success_harness exited ${rc}")
endif()
# MG-554 FR-007 and MG-556 FR-006: these hold in this run too, not only in the recorded one.
execute_process(COMMAND "${CHECKER}" task-success --root "${ROOT}" "${OUT}" --require "${REQUIRE}"
                        --require-acceptance professional:shared_revision=met
                        --require-acceptance professional:no_inactive_track_change=met
                        --require-acceptance collaborative:draft_persists=met --require-acceptance collaborative:main_protected=met
                RESULT_VARIABLE rc2 OUTPUT_VARIABLE out2 ERROR_VARIABLE err2)
message("${out2}${err2}")
if(NOT rc2 EQUAL 0)
    message(FATAL_ERROR "task_success_check exited ${rc2}")
endif()
execute_process(COMMAND "${EXE}" ${PROGRAM} --plan "${PLAN}" --out "${OUT}" --runs 1 --counts-only RESULT_VARIABLE rc3 OUTPUT_QUIET ERROR_QUIET)
if(NOT rc3 EQUAL 3)
    message(FATAL_ERROR "existing report not refused (exit ${rc3})")
endif()
execute_process(COMMAND "${EXE}" ${PROGRAM} --plan "${PLAN}" --runs 1 --counts-only RESULT_VARIABLE rc4 OUTPUT_QUIET ERROR_QUIET)
if(NOT rc4 EQUAL 2)
    message(FATAL_ERROR "missing --out not refused as usage (exit ${rc4})")
endif()
# FR-011: the bound on the time is part of the usage (at least 10 s), and an unknown journey is refused before any run.
execute_process(COMMAND "${EXE}" ${PROGRAM} --plan "${PLAN}" --out "${OUT}.none" --counts-only --timeout-s 5 RESULT_VARIABLE rc6 OUTPUT_QUIET ERROR_QUIET)
execute_process(COMMAND "${EXE}" ${PROGRAM} --plan "${PLAN}" --out "${OUT}.none" --counts-only --journeys nosuch RESULT_VARIABLE rc7 OUTPUT_QUIET ERROR_QUIET)
if(NOT rc6 EQUAL 2 OR NOT rc7 EQUAL 2 OR EXISTS "${OUT}.none")
    message(FATAL_ERROR "a timeout of 5 s or an unknown journey was not refused (exit ${rc6}, ${rc7})")
endif()
execute_process(COMMAND "${EXE}" ${PROGRAM} --check-dialogs RESULT_VARIABLE rc5 OUTPUT_VARIABLE out5 ERROR_VARIABLE err5)  # MG-5296
message("${out5}${err5}")
if(NOT rc5 EQUAL 0)
    message(FATAL_ERROR "the harness's rules for dialogs failed (exit ${rc5})")
endif()
message("task_success smoke: OK")
