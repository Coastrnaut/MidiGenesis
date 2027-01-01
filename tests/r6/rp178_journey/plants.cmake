# MG-2721 (FR-005, FR-008): the journey notices each of the seven RP-178 fixes when it is taken out, at its own step, and it fails
# when a program is missing.
#   cmake -DTESTS=<mg_core_tests> -DWS_MCP=<exe> -DWS=<exe> -DCLI=<exe> -DCORPUS=<dir> -DWORK=<dir> -P plants.cmake
cmake_minimum_required(VERSION 3.25)
foreach(plant P1 P2 P3 P4 P5 P6 P7)
    execute_process(COMMAND "${TESTS}" rp178_journey_check "${WS_MCP}" "${WS}" "${CLI}" "${CORPUS}" "${WORK}/${plant}" --plant ${plant}
                    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT code EQUAL 0 OR NOT out MATCHES "rp178_journey_check plant ${plant}: OK")
        message(FATAL_ERROR "plant ${plant} (exit ${code}):\n${out}${err}")
    endif()
    message(STATUS "plant ${plant}: OK")
endforeach()

execute_process(COMMAND "${TESTS}" rp178_journey_check "${WORK}/no-such-host" "${WS}" "${CLI}" "${CORPUS}" "${WORK}/missing"
                RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT code EQUAL 1 OR NOT out MATCHES "step validate: FAIL missing " OR out MATCHES "rp178_journey_check: OK")
    message(FATAL_ERROR "a missing program (exit ${code}):\n${out}${err}")
endif()
message(STATUS "rp178_journey_plants: OK")
