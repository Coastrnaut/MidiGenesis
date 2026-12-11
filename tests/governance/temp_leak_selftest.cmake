# MG-1199 (US2, FR-009): self-test of governance.temp_leak's first-run mode with planted subjects.
#
#   cmake -DCTEST=<ctest> -DWORK=<scratch dir> -DROOT=<checkout> -DCHECK=<tests/governance/temp_leak.cmake>
#         -P tests/governance/temp_leak_selftest.cmake
#
# A scratch "build" folder holds a hand-written CTestTestfile.cmake with four planted subjects, each with its own TEMP
# root, the invocation marker temp-leak/invocation.start and the subjects' "ran" stamps:
#   planted_leak   current stamp, leak.txt left in its root                    -> the check fails naming leak.txt
#   planted_held   current stamp, a child process holds held.txt open in it    -> the check fails naming held.txt
#   planted_clean  current stamp, empty root                                    -> judged from its first run, OK
#   planted_stale  stamp older than the marker (another invocation)             -> re-run by the check, OK
# The child process is started here, its process id recorded, and only that process is stopped afterwards.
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

# Case 2: a leaked child process that keeps held.txt open in the subject's root
set(held_root "${build}/test-temp/planted_held")
set(pid "")
if(WIN32)
    execute_process(COMMAND powershell -NoProfile -NonInteractive -Command
        "$p = Start-Process -PassThru -WindowStyle Hidden powershell -ArgumentList '-NoProfile','-NonInteractive','-Command',\"`$f=[IO.File]::Open('${held_root}/held.txt','Create'); Start-Sleep 120\"; $p.Id"
        OUTPUT_VARIABLE pid OUTPUT_STRIP_TRAILING_WHITESPACE)
else()
    execute_process(COMMAND sh -c "(exec 3>'${held_root}/held.txt'; sleep 120) >/dev/null 2>&1 & echo $!"
                    OUTPUT_VARIABLE pid OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
foreach(_i RANGE 1 40)  # wait (at most about 20 s) until the child has opened the file
    if(EXISTS "${held_root}/held.txt")
        break()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
endforeach()
message("temp_leak_selftest: child process ${pid} holds ${held_root}/held.txt")
run_check(held "^planted_held$" rc text)
if(rc EQUAL 0 OR NOT text MATCHES "LEFT planted_held/held.txt")
    list(APPEND failures "leaked child process: want FAIL naming planted_held/held.txt")
endif()
if(pid MATCHES "^[0-9]+$")  # stop only the process started above, by its recorded id
    if(WIN32)
        execute_process(COMMAND taskkill /F /PID ${pid} OUTPUT_QUIET ERROR_QUIET)
    else()
        execute_process(COMMAND kill ${pid} OUTPUT_QUIET ERROR_QUIET)
    endif()
else()
    list(APPEND failures "leaked child process: no process id recorded ('${pid}')")
endif()

# Case 3: a clean subject judged from its first run and a stale stamp that is re-run
run_check(clean "^(planted_clean|planted_stale)$" rc text)
if(NOT rc EQUAL 0 OR NOT text MATCHES "temp_leak: OK")
    list(APPEND failures "clean subject: want OK")
endif()
if(NOT text MATCHES "\\[first\\] planted_clean \\(0 leftovers\\)" OR NOT text MATCHES "\\[run \\] planted_stale"
   OR NOT text MATCHES "first-run 1, re-run 1")
    list(APPEND failures "clean/stale: want planted_clean judged from its first run and planted_stale re-run")
endif()

if(failures)
    string(REPLACE ";" "\n  " failures "${failures}")
    message(FATAL_ERROR "temp_leak_selftest: FAILED\n  ${failures}")
endif()
file(REMOVE_RECURSE "${WORK}")
message("temp_leak_selftest: OK (leaked file and leaked child process fail, clean first-run and stale re-run pass)")
