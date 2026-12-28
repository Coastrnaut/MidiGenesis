cmake_minimum_required(VERSION 3.25)
# MG-4365: CTest governance.own_consent_store (judged by its exit code). No test uses the consents of the person whose computer
# it runs on. Writes the configured test list and gives it to `mg_repo_check own-consent-store`, whose planted cases are in its
# self-test.
#   cmake -DCTEST=<ctest> -DBUILD_DIR=<dir> -DCONFIG=<cfg> -DREPO_CHECK=<mg_repo_check> -DWORK=<dir> -P own_consent_store.cmake
foreach(v CTEST BUILD_DIR REPO_CHECK WORK)
    if(NOT ${v})
        message(FATAL_ERROR "own_consent_store: ${v} is required")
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
    message(FATAL_ERROR "own_consent_store: ctest --show-only failed (${rc}): ${err}")
endif()
execute_process(COMMAND "${REPO_CHECK}" own-consent-store --ctest-json "${WORK}/ctest.json" --build-dir "${BUILD_DIR}" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "own_consent_store: mg_repo_check own-consent-store exited with ${rc}")
endif()
message("own_consent_store: OK")
