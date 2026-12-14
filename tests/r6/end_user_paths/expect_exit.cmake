# MG-835 (plan item 259, RP-178 F7-01): exact exit-code check for CLI error paths. Included by exit_codes.cmake.
#   mg_expect_exit(<name> <code> <message regex> <command> [args...])
# Runs the command and stops with message(FATAL_ERROR) unless its exit code equals <code> and its stdout plus stderr
# match <message regex>. A crash or any other code (CTest WILL_FAIL accepted any non-zero exit) fails. Harness plant:
# a non-empty PLANT_CODE replaces the observed exit code (the product is never changed).
function(mg_expect_exit name code regex)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(DEFINED PLANT_CODE AND NOT PLANT_CODE STREQUAL "")
        set(rc "${PLANT_CODE}")
    endif()
    set(all "${out}${err}")
    if(NOT rc STREQUAL "${code}")
        message(FATAL_ERROR "expect_exit: FAIL ${name}: exit ${rc}, expected ${code}\n${all}")
    endif()
    if(NOT all MATCHES "${regex}")
        message(FATAL_ERROR "expect_exit: FAIL ${name}: output does not match '${regex}'\n${all}")
    endif()
    message("expect_exit: OK ${name} ${rc}")
endfunction()
