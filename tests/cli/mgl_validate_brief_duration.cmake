# MG-1978 cli.mgl_validate_brief_duration (specs/1978-mg-1978-mgl-plan-and-diagnostics-system-persist): `mgl validate
# --brief` warns when the plan's length is outside the brief's duration_seconds tolerance; the exit code is unchanged.
# cmake -DEXE=<midigenesis> -DFX=<tests/fixtures/mgl/mg1978> -P mgl_validate_brief_duration.cmake; prints
# "mgl_validate_brief_duration: OK".
cmake_minimum_required(VERSION 3.25)
function(run expect)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT "${rc}" STREQUAL "${expect}")
        message(FATAL_ERROR "exit ${rc}, expected ${expect}: ${ARGN}\nstdout:\n${out}\nstderr:\n${err}")
    endif()
    set(LAST_OUT "${out}${err}" PARENT_SCOPE)
endfunction()
function(expect_in text)
    if(NOT LAST_OUT MATCHES "${text}")
        message(FATAL_ERROR "missing '${text}' in:\n${LAST_OUT}")
    endif()
endfunction()
function(expect_not_in text)
    if(LAST_OUT MATCHES "${text}")
        message(FATAL_ERROR "unexpected '${text}' in:\n${LAST_OUT}")
    endif()
endfunction()
# One minute against a 3-minute brief: the warning, exit 0.
run(0 mgl validate "${FX}/one_minute.mgl" --brief "${FX}/brief_180.json")
expect_in("warning mgl\\.sem\\.brief_duration_mismatch: plan lasts 1:00; the brief asks for 3:00 \\(allowed 2:42 to 3:18\\)")
# Within the tolerance: none.
run(0 mgl validate "${FX}/three_minutes.mgl" --brief "${FX}/brief_180.json")
expect_not_in("brief_duration_mismatch")
# A brief without a length: none.
run(0 mgl validate "${FX}/one_minute.mgl" --brief "${FX}/brief_none.json")
expect_not_in("brief_duration_mismatch")
# Without --brief: none.
run(0 mgl validate "${FX}/one_minute.mgl")
expect_not_in("brief_duration_mismatch")
# --json lists the code.
run(0 mgl validate "${FX}/one_minute.mgl" --brief "${FX}/brief_180.json" --json)
expect_in("\"code\": *\"mgl\\.sem\\.brief_duration_mismatch\"")
message("mgl_validate_brief_duration: OK")
