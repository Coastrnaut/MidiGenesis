# MG-912 evidence.r7_cards (SC-002, SC-003): `mg_evidence cards fold|check` against evidence.py validity
# write|check|summary-check on two temporary roots holding copies of the experiments file and the metric cards
# (tests/evidence/cards/oracle.py: the no-result fold, planted E41/E43/E44 results, refusals and planted breaks), both
# rendered by the slot's midigenesis_ws. `cmake -P` with -DEXE -DSTUDIO -DPYTHON -DWORK. Writes only below WORK.
cmake_minimum_required(VERSION 3.25)
foreach(v EXE STUDIO PYTHON WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r7_cards: -D${v} is required")
    endif()
endforeach()
set(ENV{QT_QPA_PLATFORM} offscreen)
execute_process(COMMAND "${PYTHON}" -I "${CMAKE_CURRENT_LIST_DIR}/oracle.py" "${EXE}" "${STUDIO}" "${WORK}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 3000)
message(STATUS "${out}${err}")
if(NOT rc EQUAL 0 OR NOT out MATCHES "failures 0")
    message(FATAL_ERROR "r7_cards: FAILED (exit ${rc})")
endif()
message(STATUS "r7_cards: OK")
