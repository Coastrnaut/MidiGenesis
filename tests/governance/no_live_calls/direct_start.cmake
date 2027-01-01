cmake_minimum_required(VERSION 3.25)
# MG-4742: CTest core.direct_start_guard (judged by its exit code).
#   cmake "-DRUNNERS=<runner>|<runner>..." -P direct_start.cmake
# Starts each test runner with `--live-call-guard`, which starts no test program, as a person or a workflow step would:
# with MG_NO_LIVE_CALLS absent, empty, 1, 0 and two values that are neither. Compares the reported state and the lines on
# standard error with specs/4879-mg-4879-every-test-program-guarded/data-model.md. MG-4879: 0 is followed only for
# `mg_qt_tests provider_smoke --key-file FILE`; with MG_TEST_GUARD_REPORT=1 the runner ends at its report, so no test program starts.
if(NOT RUNNERS)
    message(FATAL_ERROR "direct_start: RUNNERS is required")
endif()
string(REPLACE "|" ";" RUNNERS "${RUNNERS}")

# The runner's standard output must be `state`, its standard error empty or one line holding `notice`.
function(expect runner setting state notice)
    if(setting STREQUAL "absent")
        set(change "--unset=MG_NO_LIVE_CALLS")
    else()
        set(change "MG_NO_LIVE_CALLS=${setting}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "${change}" "${runner}" --live-call-guard
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60
                    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_STRIP_TRAILING_WHITESPACE)
    set(ok ON)
    if(NOT rc EQUAL 0 OR NOT out STREQUAL state)
        set(ok OFF)
    elseif(notice STREQUAL "")
        if(NOT err STREQUAL "")
            set(ok OFF)
        endif()
    else()
        string(FIND "${err}" "${notice}" at)
        if(at EQUAL -1 OR err MATCHES "\n")
            set(ok OFF)
        endif()
    endif()
    if(NOT ok)
        message(FATAL_ERROR "direct_start: ${runner} with MG_NO_LIVE_CALLS '${setting}': exit ${rc}, output '${out}', "
                            "standard error '${err}'; expected '${state}' and '${notice}'")
    endif()
endfunction()

set(on "MG_NO_LIVE_CALLS=1 guard=on")
set(n 0)
foreach(runner IN LISTS RUNNERS)
    expect("${runner}" absent "${on}" "")
    expect("${runner}" "" "${on}" "")
    expect("${runner}" 1 "${on}" "")
    expect("${runner}" 0 "${on}" "MG_NO_LIVE_CALLS=0 is followed only for mg_qt_tests provider_smoke --key-file FILE; the guard is ON")
    expect("${runner}" true "${on}" "MG_NO_LIVE_CALLS='true' is not 0 or 1; the guard is ON")
    expect("${runner}" 01 "${on}" "MG_NO_LIVE_CALLS='01' is not 0 or 1; the guard is ON")
    math(EXPR n "${n} + 1")
endforeach()

# The report of the Qt runner for one command line. The file named after --key-file does not exist and is never read.
function(report setting state)
    if(setting STREQUAL "absent")
        set(change "--unset=MG_NO_LIVE_CALLS")
    else()
        set(change "MG_NO_LIVE_CALLS=${setting}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env MG_TEST_GUARD_REPORT=1 "${change}" "${qt_runner}" ${ARGN}
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 60 OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 86 OR NOT out STREQUAL "mg-test-start-guard/1 ${state}")
        message(FATAL_ERROR "direct_start: '${ARGN}' with MG_NO_LIVE_CALLS '${setting}': exit ${rc}, output '${out}', "
                            "standard error '${err}'; expected '${state}'")
    endif()
endfunction()
set(qt_runner "${RUNNERS}")
list(FILTER qt_runner INCLUDE REGEX "mg_qt_tests")
if(qt_runner)
    report(0 "MG_NO_LIVE_CALLS=0 guard=off" provider_smoke --key-file no-such-key-file --out-root none)
    report(absent "${on}" provider_smoke --key-file no-such-key-file --out-root none)
    report(1 "${on}" provider_smoke --key-file no-such-key-file --out-root none)
    report(0 "${on}" provider_smoke --skip-claude --out-root none)
    report(0 "${on}" provider_smoke --out-root none --key-file)
    report(0 "${on}" provider_smoke --key-file --out-root none)
    report(0 "${on}" hybrid_run --key-file no-such-key-file)
    report(0 "${on}" test_hybrid_run)
endif()
message("direct_start: OK runners=${n} values=6")
