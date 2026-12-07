# governance.job_run (chore C6): mg_job_run keeps the command's whole process tree in a kill-on-close job, so killing the
# runner, or the build token wrapper above it, leaves no orphan behind.
# Inputs: ROOT (source dir), RUNNER (mg_job_run), PROBE (mg_error_mode_probe), WORK (scratch dir).
#
# A planted tree: outer.cmake starts writer.cmake, which sleeps 8 s and then writes a marker file. Each case starts the
# tree and kills its top process after 3 s (execute_process TIMEOUT); a surviving writer would write its marker. Output
# goes to files, never pipes, so a survivor cannot hold the caller's pipe open.
cmake_minimum_required(VERSION 3.25)
if(NOT CMAKE_HOST_WIN32)
    message(STATUS "job run: OK (not Windows: the runner execs the command; nothing to check)")
    return()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/tokens")
set(_fail "")

function(_expect name expect)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc STREQUAL "${expect}")
        message(FATAL_ERROR "job run case '${name}': expected exit ${expect}, got ${rc}\n${out}\n${err}")
    endif()
    set(_last_out "${out}" PARENT_SCOPE)
    message(STATUS "job run case '${name}': exit ${rc} as expected")
endfunction()

# 1-3. Exit codes pass through; arguments with spaces reach the command unchanged.
_expect(success 0 "${RUNNER}" "${CMAKE_COMMAND}" -E true)
_expect(failure 1 "${RUNNER}" "${CMAKE_COMMAND}" -E false)
_expect(quoting 0 "${RUNNER}" "${CMAKE_COMMAND}" -E echo "a b" "c\"d")
if(NOT _last_out MATCHES "^a b c\"d")
    message(FATAL_ERROR "job run case 'quoting': arguments changed: '${_last_out}'")
endif()
# 4. No command is a usage error.
_expect(no_command 2 "${RUNNER}")

file(WRITE "${WORK}/writer.cmake" "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E sleep 8)\nfile(WRITE \"\${MARK}\" survived)\n")
file(WRITE "${WORK}/outer.cmake"
     "execute_process(COMMAND \"${CMAKE_COMMAND}\" \"-DMARK=\${MARK}\" -P \"${WORK}/writer.cmake\")\n")

function(_start_and_kill name)
    execute_process(COMMAND ${ARGN} "${CMAKE_COMMAND}" "-DMARK=${WORK}/${name}.marker" -P "${WORK}/outer.cmake"
                    TIMEOUT 3 RESULT_VARIABLE rc OUTPUT_FILE "${WORK}/${name}.out" ERROR_FILE "${WORK}/${name}.err")
    message(STATUS "job run case '${name}': top process stopped (${rc})")
endfunction()

# 5. Killing the runner ends the tree.
_start_and_kill(runner_killed "${RUNNER}")
# 6. Killing the build token wrapper (the agents' real case) ends the tree it started through the runner.
_start_and_kill(wrapper_killed "${CMAKE_COMMAND}" "-DTOKEN_DIR=${WORK}/tokens" "-DJOB_RUNNER=${RUNNER}"
                -P "${ROOT}/cmake/build_token.cmake" --)
# 7. The agents' real case: `start /b` detaches a child that ignores Ctrl+C, and its parent ends normally while the
# child runs on. The runner ends every leftover process when its command ends (cmd is the only way to start such a
# child). The detaching script writes to files, never pipes, so it does not wait for the child.
file(WRITE "${WORK}/detach.cmake"
     "execute_process(COMMAND cmd /c start /b \"\" \"${CMAKE_COMMAND}\" \"-DMARK=\${MARK}\" -P \"${WORK}/writer.cmake\"\n"
     "                OUTPUT_FILE \"\${MARK}.out\" ERROR_FILE \"\${MARK}.err\")\n")
execute_process(COMMAND "${RUNNER}" "${CMAKE_COMMAND}" "-DMARK=${WORK}/leftover_ended.marker" -P "${WORK}/detach.cmake"
                RESULT_VARIABLE _rc OUTPUT_FILE "${WORK}/leftover_ended.out" ERROR_FILE "${WORK}/leftover_ended.err")
message(STATUS "job run case 'leftover_ended': command ended (${_rc})")
# Controls (reported, not checked): the same trees without the runner.
_start_and_kill(control_no_runner)
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMARK=${WORK}/control_leftover.marker" -P "${WORK}/detach.cmake"
                OUTPUT_FILE "${WORK}/control_leftover.out" ERROR_FILE "${WORK}/control_leftover.err")
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 12)

# 8-9. Error mode (lead 2026-12-06): a process under the runner, started directly (8) or through cmake, which starts
# processes the way ctest does (9), inherits SEM_FAILCRITICALERRORS (0x1) and SEM_NOGPFAULTERRORBOX (0x2), so a test
# that fails during loader init (0xC0000142) gets no modal "Application Error" dialog.
function(_expect_mode name)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0 OR NOT out MATCHES "error mode: ([0-9]+)")
        message(FATAL_ERROR "job run case '${name}': the probe did not report its error mode (exit ${rc})
${out}
${err}")
    endif()
    math(EXPR bits "${CMAKE_MATCH_1} & 3")
    if(NOT bits EQUAL 3)
        message(FATAL_ERROR "job run case '${name}': inherited error mode ${CMAKE_MATCH_1} lacks SEM_FAILCRITICALERRORS or SEM_NOGPFAULTERRORBOX")
    endif()
    message(STATUS "job run case '${name}': inherited error mode ${CMAKE_MATCH_1} (no modal boxes)")
endfunction()
_expect_mode(error_mode_direct "${RUNNER}" "${PROBE}")
_expect_mode(error_mode_through_cmake "${RUNNER}" "${CMAKE_COMMAND}" -E env MG_PROBE=1 "${PROBE}")
# Control (reported, not checked): the probe without the runner shows the mode this test itself inherited.
execute_process(COMMAND "${PROBE}" OUTPUT_VARIABLE _mode_out ERROR_QUIET)
string(STRIP "${_mode_out}" _mode_out)
message(STATUS "job run control_error_mode: without the runner the probe reports '${_mode_out}'")

foreach(name runner_killed wrapper_killed leftover_ended)
    if(EXISTS "${WORK}/${name}.marker")
        message(FATAL_ERROR "job run case '${name}': an orphaned process outlived the kill and wrote its marker")
    endif()
endforeach()
foreach(name control_no_runner control_leftover)
    if(EXISTS "${WORK}/${name}.marker")
        message(STATUS "job run ${name}: without the runner the orphan survived (the defect the runner fixes)")
    else()
        message(STATUS "job run ${name}: without the runner no orphan survived on this host")
    endif()
endforeach()
message(STATUS "job run: OK (9 cases)")
