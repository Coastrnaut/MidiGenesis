# governance.r8_retirement (MG-1087, R8F03): the retirement record tests/governance/retirement.json checked against
# this build's own CTest registry (`ctest --show-only=json-v1`, no cached list) and the MG-1004 disposition table.
#   -DREPO_CHECK=<mg_repo_check> -DREPO=<repository> -DCTEST=<ctest> -DBUILD_DIR=<build tree> -DCONFIG=<config>
#   -DWORK=<scratch dir>
cmake_minimum_required(VERSION 3.28)
foreach(v REPO_CHECK REPO CTEST BUILD_DIR CONFIG WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "retirement_list.cmake: -D${v} is required")
    endif()
endforeach()
file(MAKE_DIRECTORY "${WORK}")
set(list "${WORK}/ctest-tests.json")
file(REMOVE "${list}")
execute_process(COMMAND "${CTEST}" --test-dir "${BUILD_DIR}" -C "${CONFIG}" --show-only=json-v1
    OUTPUT_FILE "${list}" ERROR_VARIABLE e RESULT_VARIABLE rc TIMEOUT 600)
if(NOT rc EQUAL 0 OR NOT EXISTS "${list}")
    message(FATAL_ERROR "retirement_list.cmake: ctest --show-only=json-v1 failed (exit ${rc}): ${e}")
endif()
execute_process(COMMAND "${REPO_CHECK}" retirement --root "${REPO}" --tests "${list}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
message("${o}${e}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "retirement_list.cmake: mg_repo_check retirement exit ${rc}")
endif()
