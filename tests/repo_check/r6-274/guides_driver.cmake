# Batch R6-274 (MG-850): driver of docs.round3_guide_mg572/573/574 and docs.round4_guide_mg604. The guide check cites
# CTest names, so the registered names come from ctest itself: this script lists them with
# `ctest --show-only=json-v1 [-C CONFIG]` in the build tree, writes the JSON to OUT and runs
# `mg_repo_check round3-guides --feature FEATURE --ctest-json OUT` (mg_repo_check starts no process).
# Inputs: -DEXE=<mg_repo_check> -DCTEST=<ctest> -DBUILD_DIR=<build tree> -DCONFIG=<config or empty> -DROOT=<repo>
#         -DFEATURE=MG-NNN -DOUT=<json file>
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
foreach(var EXE CTEST BUILD_DIR ROOT FEATURE OUT)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "guides_driver: -D${var}=... is required")
    endif()
endforeach()
set(config_args)
if(DEFINED CONFIG AND NOT CONFIG STREQUAL "")
    set(config_args -C "${CONFIG}")
endif()
execute_process(COMMAND "${CTEST}" --show-only=json-v1 ${config_args}
    WORKING_DIRECTORY "${BUILD_DIR}"
    RESULT_VARIABLE list_rc OUTPUT_VARIABLE list_json ERROR_VARIABLE list_err)
if(NOT list_rc EQUAL 0)
    string(SUBSTRING "${list_err}" 0 200 list_err)
    message("round3 guide ${FEATURE}: cannot list tests: ctest failed with exit ${list_rc}: ${list_err}")
    message(FATAL_ERROR "guides_driver: ctest --show-only failed")
endif()
get_filename_component(out_dir "${OUT}" DIRECTORY)
file(MAKE_DIRECTORY "${out_dir}")
file(WRITE "${OUT}" "${list_json}")
execute_process(COMMAND "${EXE}" round3-guides --root "${ROOT}" --feature "${FEATURE}" --ctest-json "${OUT}"
    RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "guides_driver: round3-guides exited ${rc}")
endif()
