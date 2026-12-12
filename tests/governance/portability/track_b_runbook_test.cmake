# MG-993 (platform and tooling L4) CTest docs.r7_track_b_runbook (judged by its exit code).
#   cmake -DREPO_CHECK=<mg_repo_check> -DROOT=<source dir> -P track_b_runbook_test.cmake
# 1. Runs `mg_repo_check track-b-runbook` on the source tree (contracts in specs/993-mg-993-linux-ci-job/contracts/).
# 2. Runs its self-test: the planted cases must each be refused and the clean case accepted.
# Portable: execute_process only; no cmd or powershell; no network.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO_CHECK ROOT)
    if(NOT ${v})
        message(FATAL_ERROR "r7_track_b_runbook: ${v} is required")
    endif()
endforeach()
execute_process(COMMAND "${REPO_CHECK}" track-b-runbook --root "${ROOT}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r7_track_b_runbook: mg_repo_check track-b-runbook exited with ${rc}")
endif()
execute_process(COMMAND "${REPO_CHECK}" track-b-runbook --self-test RESULT_VARIABLE src OUTPUT_VARIABLE sout ERROR_VARIABLE serr)
message("${sout}${serr}")
if(NOT src EQUAL 0)
    message(FATAL_ERROR "r7_track_b_runbook: the self-test (planted cases) failed with ${src}")
endif()
string(STRIP "${out}" out)
message("r7_track_b_runbook: OK (${out}; planted cases refused)")
