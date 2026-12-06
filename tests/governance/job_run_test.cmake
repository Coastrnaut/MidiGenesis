# governance.job_run (chore C6): mg_job_run keeps the command's whole process tree in a kill-on-close job, so killing the
# runner, or the build token wrapper above it, leaves no orphan behind.
# Inputs: ROOT (source dir), RUNNER (mg_job_run), WORK (scratch dir).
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
# Control (reported, not checked): without the runner the writer outlives its killed parent on most hosts.
_start_and_kill(control_no_runner)
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 12)

foreach(name runner_killed wrapper_killed)
    if(EXISTS "${WORK}/${name}.marker")
        message(FATAL_ERROR "job run case '${name}': an orphaned process outlived the kill and wrote its marker")
    endif()
endforeach()
if(EXISTS "${WORK}/control_no_runner.marker")
    message(STATUS "job run control: without the runner the orphan survived (the defect the runner fixes)")
else()
    message(STATUS "job run control: without the runner no orphan survived on this host")
endif()
message(STATUS "job run: OK (6 cases)")
