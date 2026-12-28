# MG-1199 (US2, FR-009): self-test of governance.temp_leak's first-run mode with planted subjects.
#
#   cmake -DCTEST=<ctest> -DWORK=<scratch dir> -DROOT=<checkout> -DCHECK=<tests/governance/temp_leak.cmake>
#         -P tests/governance/temp_leak_selftest.cmake
#
# A scratch "build" folder holds a hand-written CTestTestfile.cmake with four planted subjects, each with its own TEMP
# root, the invocation marker temp-leak/invocation.start and the subjects' "ran" stamps:
#   planted_leak   current stamp, leak.txt left in its root                    -> the check fails naming leak.txt
#   planted_held   current stamp, held.txt held open in it (file lock)         -> the check fails naming held.txt
#   planted_clean  current stamp, empty root                                    -> judged from its first run, OK
#   planted_stale  stamp older than the marker (another invocation)             -> re-run by the check, OK
#   planted_skip   current stamp pass=no, its output names its skip expression -> skipped, not failed, OK
#   planted_skip2  no stamp; re-run, prints its skip expression               -> skipped, not failed, OK
#   planted_failed current stamp pass=no, output without the skip expression   -> the check fails naming it
#   planted_broken current stamp exit=3 pass=no, half.txt left in its root     -> "cannot judge" with the exit code (FR-006);
#                  its root is not counted and it is not run again
# The stamp runner itself (tests/cmake/mg_test_stamp_run.cmake) is run once with a command that prints its arguments:
# each must arrive unchanged, also with a semicolon, empty or with a backslash at its end.
# Prints `temp_leak_selftest: OK` when every case behaves as listed.
cmake_minimum_required(VERSION 3.28)
foreach(_v CTEST WORK ROOT CHECK)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "temp_leak_selftest: -D${_v}= is required")
    endif()
endforeach()

set(build "${WORK}/build")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${build}/temp-leak")
set(subjects planted_leak planted_held planted_clean planted_stale)
set(testfile "# planted by tests/governance/temp_leak_selftest.cmake\n")
foreach(s IN LISTS subjects)
    file(MAKE_DIRECTORY "${build}/test-temp/${s}")
    string(APPEND testfile "add_test(${s} \"${CMAKE_COMMAND}\" \"-E\" \"echo\" \"${s}: OK\")\n"
           "set_tests_properties(${s} PROPERTIES ENVIRONMENT \"TEMP=${build}/test-temp/${s};TMP=${build}/test-temp/${s};"
           "TMPDIR=${build}/test-temp/${s}\" PASS_REGULAR_EXPRESSION \"${s}: OK\")\n")
endforeach()
# Tests that skip themselves (as research.r7_equiv_e50 does without the pinned Python): "<name>: Not Run".
foreach(s planted_skip planted_skip2 planted_failed planted_broken)
    file(MAKE_DIRECTORY "${build}/test-temp/${s}")
    string(APPEND testfile "add_test(${s} \"${CMAKE_COMMAND}\" \"-E\" \"echo\" \"${s}: Not Run\")\n"
           "set_tests_properties(${s} PROPERTIES ENVIRONMENT \"TEMP=${build}/test-temp/${s};TMP=${build}/test-temp/${s};"
           "TMPDIR=${build}/test-temp/${s}\" PASS_REGULAR_EXPRESSION \"${s}: OK\" SKIP_REGULAR_EXPRESSION \"${s}: Not Run\")\n")
endforeach()
file(WRITE "${build}/CTestTestfile.cmake" "${testfile}")

# The marker of "this invocation" and the stamps: three current ones and one written before the marker.
set(marker_us 2000000000000000)
file(WRITE "${build}/temp-leak/invocation.start" "run_id=selftest-run\nstart_utc=2033-05-18T03:33:20.000000Z\nstart_us=${marker_us}\n")
foreach(s planted_leak planted_held planted_clean)
    file(WRITE "${build}/temp-leak/${s}.ran"
         "invocation=selftest-run\nrun_id=${s}-1\nstart_utc=x\nstart_us=2000000000000001\nend_utc=y\nexit=0\npass=yes\n")
endforeach()
file(WRITE "${build}/temp-leak/planted_stale.ran"
     "invocation=earlier-run\nrun_id=stale-1\nstart_utc=x\nstart_us=1999999999999999\nend_utc=y\nexit=0\npass=yes\n")
file(WRITE "${build}/test-temp/planted_leak/leak.txt" "planted leak\n")
foreach(s planted_skip planted_failed)
    file(WRITE "${build}/temp-leak/${s}.ran"
         "invocation=selftest-run\nrun_id=${s}-1\nstart_utc=x\nstart_us=2000000000000001\nend_utc=y\nexit=0\npass=no\n")
endforeach()
file(WRITE "${build}/temp-leak/planted_skip.out" "planted_skip: Not Run\n")
file(WRITE "${build}/temp-leak/planted_failed.out" "FAIL: something\n")
file(WRITE "${build}/temp-leak/planted_broken.ran"
     "invocation=selftest-run\nrun_id=planted_broken-1\nstart_utc=x\nstart_us=2000000000000001\nend_utc=y\nexit=3\npass=no\n")
file(WRITE "${build}/temp-leak/planted_broken.out" "FAIL: something\n")
file(WRITE "${build}/test-temp/planted_broken/half.txt" "left by a test that stopped half way\n")

set(failures "")
function(run_check name regex out_rc out_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DCTEST=${CTEST}" "-DBUILD=${build}" "-DCONFIG="
                            "-DWORK=${WORK}/check-${name}" "-DROOT=${ROOT}" "-DTESTS=${regex}" -P "${CHECK}"
                    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
    message("---- case ${name} (exit ${rc})\n${o}${e}")
endfunction()

# Case 1: a leaked file
run_check(leak "^planted_leak$" rc text)
if(rc EQUAL 0 OR NOT text MATCHES "LEFT planted_leak/leak.txt" OR NOT text MATCHES "temp_leak: FAILED")
    list(APPEND failures "leaked file: want FAIL naming planted_leak/leak.txt")
endif()
if(NOT text MATCHES "first-run 1, re-run 0")
    list(APPEND failures "leaked file: want it judged from its first run")
endif()

# Case 2: a file still held open in the subject's root (as a leaked child process would hold it). The holder is this
# script itself: file(LOCK) keeps held.txt open for the whole check run, which starts as a separate process; no shell
# or helper process is started (tooling portability rule), and the lock is released right after.
set(held_root "${build}/test-temp/planted_held")
file(LOCK "${held_root}/held.txt" GUARD FILE RESULT_VARIABLE lock_rc TIMEOUT 10)
if(NOT lock_rc EQUAL 0)
    list(APPEND failures "held file: could not hold ${held_root}/held.txt open (${lock_rc})")
endif()
run_check(held "^planted_held$" rc text)
if(rc EQUAL 0 OR NOT text MATCHES "LEFT planted_held/held.txt")
    list(APPEND failures "held file: want FAIL naming planted_held/held.txt")
endif()
file(LOCK "${held_root}/held.txt" RELEASE)

# Case 3: a clean subject judged from its first run and a stale stamp that is re-run
run_check(clean "^(planted_clean|planted_stale)$" rc text)
if(NOT rc EQUAL 0 OR NOT text MATCHES "temp_leak: OK")
    list(APPEND failures "clean subject: want OK")
endif()
if(NOT text MATCHES "\\[first\\] planted_clean \\(0 leftovers\\)" OR NOT text MATCHES "\\[run \\] planted_stale"
   OR NOT text MATCHES "first-run 1, re-run 1")
    list(APPEND failures "clean/stale: want planted_clean judged from its first run and planted_stale re-run")
endif()

# Case 5: a test that skipped itself is not a failure (from its stamp, and re-run); a failed one still is
run_check(skip "^(planted_skip|planted_skip2)$" rc text)
if(NOT rc EQUAL 0 OR NOT text MATCHES "temp_leak: OK" OR NOT text MATCHES "\\[skip\\] planted_skip:"
   OR NOT text MATCHES "\\[skip\\] planted_skip2 ")
    list(APPEND failures "skipped subjects: want OK with both named as skipped")
endif()
run_check(failed "^planted_failed$" rc text)
if(rc EQUAL 0 OR NOT text MATCHES "\\[FAIL\\] planted_failed")
    list(APPEND failures "failed subject: want FAIL naming planted_failed although it has a skip expression")
endif()

# Case 6 (FR-006): a subject that ran in this invocation and failed can't be judged. The check says so with its exit code, in
# its own line and in the last one, and neither runs it again nor counts what it left.
run_check(broken "^planted_broken$" rc text)
string(REGEX REPLACE "[ \r\n]+" " " flat "${text}")  # CMake wraps the text of an error
if(rc EQUAL 0 OR NOT text MATCHES "\\[FAIL\\] planted_broken: cannot judge \\(ran in this invocation and failed: exit 3\\)"
   OR NOT flat MATCHES "the leak count cannot be judged, these tests failed: planted_broken \\(ran in this invocation and failed: exit 3\\)"
   OR NOT text MATCHES "first-run 1, re-run 0; leftovers 0" OR text MATCHES "LEFT planted_broken")
    list(APPEND failures "subject that failed in this run: want 'cannot judge' with exit 3, not run again, nothing counted")
endif()

# Case 4: the stamp runner passes every argument on whole (it needs CMake 3.29, as in MidiGenesisParamTests.cmake)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
    file(WRITE "${WORK}/args.cmake" [=[
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(i RANGE 4 ${last})
    message("arg <${CMAKE_ARGV${i}}>")
endforeach()
]=])
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DSTAMP_DIR=${WORK}/stamps" -DTEST=planted_args
                            -P "${ROOT}/tests/cmake/mg_test_stamp_run.cmake" --
                            "${CMAKE_COMMAND}" -P "${WORK}/args.cmake" -- "-DLIST=a;b" "" "C:\\dir\\" "last one"
                    OUTPUT_VARIABLE text ERROR_VARIABLE e RESULT_VARIABLE rc)
    string(REPLACE "\r" "" text "${text}")
    message("---- case arguments (exit ${rc})\n${text}${e}")
    string(FIND "${text}" "arg <-DLIST=a;b>\narg <>\narg <C:\\dir\\>\narg <last one>\n" at)
    if(NOT rc EQUAL 0 OR at EQUAL -1)
        list(APPEND failures "arguments: want the four arguments unchanged through the stamp runner")
    endif()
endif()

if(failures)
    string(REPLACE ";" "\n  " failures "${failures}")
    message(FATAL_ERROR "temp_leak_selftest: FAILED\n  ${failures}")
endif()
file(REMOVE_RECURSE "${WORK}")
message("temp_leak_selftest: OK (leaked file and leaked child process fail, clean first-run and stale re-run pass, skipped subjects pass, a failed one fails and cannot be judged)")
