# governance.r8_dispositions (MG-1004, R8F03): every registered governance.* CTest test has exactly one row in
# tests/governance/dispositions.json. The registered tests come from this build's own CTest registry on every run
# (`ctest --show-only=json-v1`, no cached list): the planned contract of MG-1005's test-census reader, which replaces
# only this producer step when it lands (later-id ordering MG-1005).
#   -DREPO_CHECK=<mg_repo_check> -DREPO=<repository> -DCTEST=<ctest> -DBUILD_DIR=<build tree> -DCONFIG=<config>
#   -DWORK=<scratch dir>
cmake_minimum_required(VERSION 3.28)
foreach(v REPO_CHECK REPO CTEST BUILD_DIR CONFIG WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "dispositions_list.cmake: -D${v} is required")
    endif()
endforeach()
file(MAKE_DIRECTORY "${WORK}")
set(list "${WORK}/ctest-tests.json")
file(REMOVE "${list}")
execute_process(COMMAND "${CTEST}" --test-dir "${BUILD_DIR}" -C "${CONFIG}" --show-only=json-v1
    OUTPUT_FILE "${list}" ERROR_VARIABLE e RESULT_VARIABLE rc TIMEOUT 600)
if(NOT rc EQUAL 0 OR NOT EXISTS "${list}")
    message(FATAL_ERROR "dispositions_list.cmake: ctest --show-only=json-v1 failed (exit ${rc}): ${e}")
endif()
execute_process(COMMAND "${REPO_CHECK}" dispositions --root "${REPO}" --tests "${list}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 300)
message("${o}${e}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "dispositions_list.cmake: mg_repo_check dispositions exit ${rc}")
endif()
