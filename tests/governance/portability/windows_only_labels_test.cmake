# MG-992 (platform and tooling L4) CTest governance.r7_windows_only_labels (judged by its exit code).
#   cmake -DCTEST=<ctest> -DBUILD_DIR=<dir> -DCONFIG=<cfg> -DREPO_CHECK=<mg_repo_check> -DREGISTRY=<registry.tsv>
#         -DPLATFORM=windows|posix -DWORK=<dir> -P windows_only_labels_test.cmake
# 1. Writes the configured test list (`ctest --show-only=json-v1`) and runs `mg_repo_check windows-only-labels` for the
#    build platform: windows_only label and MG_SKIP_REASON together, reasons of 10+ characters, enabled on Windows,
#    disabled elsewhere, no stale registry name on Windows (tests/windows_only.cmake).
# 2. Runs the check's self-test: 5 planted listings (missing reason, reason without label, disabled on Windows, enabled
#    off Windows, stale registry name) plus a short reason and a bad platform, each refused.
# Portable: execute_process and file() only; no cmd or powershell. Starts no network connection.
cmake_minimum_required(VERSION 3.25)
foreach(v CTEST BUILD_DIR REPO_CHECK REGISTRY PLATFORM WORK)
    if(NOT ${v})
        message(FATAL_ERROR "r7_windows_only_labels: ${v} is required")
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
    message(FATAL_ERROR "r7_windows_only_labels: ctest --show-only failed (${rc}): ${err}")
endif()
execute_process(COMMAND "${REPO_CHECK}" windows-only-labels --ctest-json "${WORK}/ctest.json" --registry "${REGISTRY}"
                        --platform "${PLATFORM}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r7_windows_only_labels: mg_repo_check windows-only-labels exited with ${rc}")
endif()
if(NOT out MATCHES "windows only labels: OK tests=([0-9]+) windows_only=([0-9]+)")
    message(FATAL_ERROR "r7_windows_only_labels: no OK line from the check")
endif()
set(n_tests "${CMAKE_MATCH_1}")
set(n_wo "${CMAKE_MATCH_2}")
execute_process(COMMAND "${REPO_CHECK}" windows-only-labels --self-test
                RESULT_VARIABLE src OUTPUT_VARIABLE sout ERROR_VARIABLE serr)
message("${sout}${serr}")
if(NOT src EQUAL 0)
    message(FATAL_ERROR "r7_windows_only_labels: the self-test (planted listings) failed with ${src}")
endif()
message("r7_windows_only_labels: OK tests=${n_tests} windows_only=${n_wo} platform=${PLATFORM} planted cases refused")
