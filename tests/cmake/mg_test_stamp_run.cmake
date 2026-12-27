# MG-1199: stamp runner for the temp_leak subjects (specs/1199-mg-1199-temp-leak-first-run-per-test-check).
# It runs one registered test command, passes its output and exact exit code through, and writes a "ran" stamp so
# governance.temp_leak can judge that test from its first run instead of running it a second time.
#
#   cmake -DSTAMP_DIR=<build>/temp-leak -DTEST=<test name> -P tests/cmake/mg_test_stamp_run.cmake -- <command> [args...]
#
# Files in STAMP_DIR:
#   <test>.ran   one key=value per line: invocation (the run_id of invocation.start when the test started, or none),
#                run_id, start_utc, start_us, then, after the command ended, end_utc, exit and pass.
#                pass=yes when the pass expression in <test>.pass_re (written at configure time) is found in the output,
#                or, without one, when the exit code is 0.
#   <test>.out   the command's output (stdout and stderr in one file, in the order written); printed to stdout after
#                the command ends, so CTest applies the registered pass expression to the same text.
#   invocation.start   written by governance.r8_test_temp_reset (run_id, start_utc, start_us); only read here.
# The stamp is first written without end_utc and exit, so a run that is killed leaves an incomplete stamp, which the
# check treats as "did not run". Needs CMake 3.29 (cmake_language(EXIT)); with an older CMake the subjects are not
# wrapped and the check re-runs them as before (tests/cmake/MidiGenesisParamTests.cmake).
cmake_minimum_required(VERSION 3.29)
foreach(_v STAMP_DIR TEST)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "mg_test_stamp_run: -D${_v}= is required")
    endif()
endforeach()

# The command is everything after "--": one quoted "${CMAKE_ARGVn}" per argument, so each arrives unchanged. In a list an
# argument with a semicolon would be split and an empty one dropped, and the test would check less than it says.
set(cmd "")
set(seen_sep FALSE)
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(i RANGE 1 ${last})
    if(seen_sep)
        string(APPEND cmd " \"\${CMAKE_ARGV${i}}\"")
    elseif("${CMAKE_ARGV${i}}" STREQUAL "--")
        set(seen_sep TRUE)
    endif()
endforeach()
if(cmd STREQUAL "")
    message(FATAL_ERROR "mg_test_stamp_run: no command after --")
endif()

file(MAKE_DIRECTORY "${STAMP_DIR}")
set(stamp "${STAMP_DIR}/${TEST}.ran")
set(out_file "${STAMP_DIR}/${TEST}.out")
set(invocation "none")
if(EXISTS "${STAMP_DIR}/invocation.start")
    file(STRINGS "${STAMP_DIR}/invocation.start" _inv REGEX "^run_id=")
    if(_inv)
        list(GET _inv 0 _inv)
        string(SUBSTRING "${_inv}" 7 -1 invocation)
    endif()
endif()
string(TIMESTAMP start_utc "%Y-%m-%dT%H:%M:%S.%fZ" UTC)
string(TIMESTAMP start_s "%s" UTC)
string(TIMESTAMP start_f "%f" UTC)
string(RANDOM LENGTH 12 ALPHABET "0123456789abcdef" rand)
set(run_id "${start_s}${start_f}-${rand}")
set(head "invocation=${invocation}\nrun_id=${run_id}\nstart_utc=${start_utc}\nstart_us=${start_s}${start_f}\n")
file(WRITE "${stamp}" "${head}")
file(REMOVE "${out_file}")

cmake_language(EVAL CODE
    "execute_process(COMMAND ${cmd} OUTPUT_FILE \"\${out_file}\" ERROR_FILE \"\${out_file}\" RESULT_VARIABLE code)")
# Pass the output through unchanged (cmake -E cat writes the bytes to stdout).
if(EXISTS "${out_file}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${out_file}")
endif()

set(exit_code "${code}")
if(NOT code MATCHES "^-?[0-9]+$")
    # a crash or a start failure ("Exit code 0xc0000005", "No such file or directory"): report it and fail
    message("mg_test_stamp_run: ${TEST}: ${code}")
    set(exit_code 1)
endif()
set(pass no)
if(EXISTS "${STAMP_DIR}/${TEST}.pass_re")
    # one expression per line; as in CTest, the test passes when any of them is found
    file(STRINGS "${STAMP_DIR}/${TEST}.pass_re" pass_res)
    set(text "")
    if(EXISTS "${out_file}")
        file(READ "${out_file}" text)
    endif()
    if(pass_res STREQUAL "")
        if(exit_code EQUAL 0)
            set(pass yes)
        endif()
    else()
        foreach(re IN LISTS pass_res)
            if(text MATCHES "${re}")
                set(pass yes)
                break()
            endif()
        endforeach()
    endif()
elseif(exit_code EQUAL 0)
    set(pass yes)
endif()
string(TIMESTAMP end_utc "%Y-%m-%dT%H:%M:%S.%fZ" UTC)
file(WRITE "${stamp}" "${head}end_utc=${end_utc}\nexit=${code}\npass=${pass}\n")
cmake_language(EXIT ${exit_code})
