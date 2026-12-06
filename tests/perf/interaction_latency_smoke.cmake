# MG-545 smoke driver: interaction_latency_bench on song160 with small counts into OUT, then the checker (--smoke).
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
file(REMOVE "${OUT}")
execute_process(COMMAND "${EXE}" ${PROGRAM} --out "${OUT}" --runs 2 --clicks 10 --drags 2 --moves 4 --cases song160 RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "interaction_latency_bench exited ${rc}")
endif()
execute_process(COMMAND "${CHECK}" ${SUB} --root "${ROOT}" "${OUT}" --smoke RESULT_VARIABLE rc2 OUTPUT_VARIABLE out2 ERROR_VARIABLE err2)
message("${out2}${err2}")
if(NOT rc2 EQUAL 0)
    message(FATAL_ERROR "interaction_latency_check exited ${rc2}")
endif()
execute_process(COMMAND "${EXE}" ${PROGRAM} --out "${OUT}" --runs 1 --clicks 1 --drags 1 --moves 1 --cases song160 RESULT_VARIABLE rc3 OUTPUT_QUIET ERROR_QUIET)
if(NOT rc3 EQUAL 3)
    message(FATAL_ERROR "existing report not refused (exit ${rc3})")
endif()
message("interaction_latency smoke: OK")

