# MG-911 evidence.r7_claims (SC-001): `mg_evidence claims holm|table` and `tables render|drift`
# against evidence.py on the planted claims and tables scenarios (tests/evidence/claims/oracle.py).
# `cmake -P` with -DEXE=<mg_evidence> -DPYTHON -DWORK. Writes only below WORK; synthetic inputs only.
cmake_minimum_required(VERSION 3.25)
foreach(v EXE PYTHON WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r7_claims: -D${v} is required")
    endif()
endforeach()
execute_process(COMMAND "${PYTHON}" -I "${CMAKE_CURRENT_LIST_DIR}/oracle.py" "${EXE}" "${WORK}" RESULT_VARIABLE rc
                OUTPUT_VARIABLE out ERROR_VARIABLE err)
message(STATUS "${out}${err}")
if(NOT rc EQUAL 0 OR NOT out MATCHES "failures 0")
    message(FATAL_ERROR "r7_claims: FAILED (exit ${rc})")
endif()
message(STATUS "r7_claims: OK")
