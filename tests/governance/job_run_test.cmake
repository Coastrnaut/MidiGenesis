# governance.job_run (chore C6): mg_job_run keeps the command's whole process tree in a kill-on-close job, so killing the
# runner, or the build token wrapper above it, leaves no orphan behind.
# Inputs: ROOT (source dir), RUNNER (mg_job_run), PROBE (mg_error_mode_probe), WORK (scratch dir).
#
# A planted tree: outer.cmake starts writer.cmake, which sleeps 8 s and then writes a marker file. Each case starts the
# tree and kills its top process after 3 s; a surviving writer would write its marker. Output goes to files, never
# pipes, so a survivor cannot hold the caller's pipe open.
#
# Chore C25: the probe's kill mode (mg_error_mode_probe --kill-after) does the kill, not execute_process TIMEOUT. CMake
# 3.29 up to 3.31.9 (and 4.0.0-4.0.4, 4.1.0-4.1.2) leave the child running when TIMEOUT is reached, so on the hosted CI
# runner the runner was never killed, the tree ran to its end and case 5 reported an orphan that no kill had made.
cmake_minimum_required(VERSION 3.25)
if(NOT CMAKE_HOST_WIN32)
    # MG-992: windows_only (tests/windows_only.cmake); never print the pass line off Windows.
    message(STATUS "SKIPPED (windows_only): Win32 job-object runner; the POSIX runner only execs the command")
    return()
endif()
foreach(_program RUNNER PROBE)  # a helper that was not built is said as that, not as a tree that ended too early
    if(NOT EXISTS "${${_program}}")
        message(FATAL_ERROR "job run: ${_program} is not built: '${${_program}}' (targets mg_job_run and mg_error_mode_probe)")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/tokens")
# Chore C23: no case may start or touch the real shared sccache server; only cases 11-12 turn the pre-start back on,
# with a stand-in sccache.exe first on PATH.
set(ENV{MG_JOB_RUN_SCCACHE} 0)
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
    execute_process(COMMAND "${PROBE}" --kill-after 3000 ${ARGN} "${CMAKE_COMMAND}" "-DMARK=${WORK}/${name}.marker"
                            -P "${WORK}/outer.cmake"
                    TIMEOUT 60 RESULT_VARIABLE rc OUTPUT_FILE "${WORK}/${name}.out" ERROR_FILE "${WORK}/${name}.err")
    if(NOT rc STREQUAL "0")
        file(READ "${WORK}/${name}.out" out)
        file(READ "${WORK}/${name}.err" err)
        message(FATAL_ERROR "job run case '${name}': the top process was not running when the kill came (${rc})\n"
                            "${out}\n${err}")
    endif()
    message(STATUS "job run case '${name}': top process killed after 3 s")
endfunction()
message(STATUS "job run: CMake ${CMAKE_VERSION}")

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

# 8-9. Error mode (lead 2026-12-06): a process under the runner, started directly (8) or through cmake (9), inherits SEM_FAILCRITICALERRORS (0x1) and SEM_NOGPFAULTERRORBOX (0x2), so a test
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
# 9b (2026-12-26): ctest starts every test with the default error mode, so the runner sets the mode on each new process.
# Without that, a test that cannot start shows an "Application Error" window on the person's screen.
get_filename_component(_bin "${CMAKE_COMMAND}" DIRECTORY)
file(MAKE_DIRECTORY "${WORK}/mode_tests")
file(WRITE "${WORK}/mode_tests/CTestTestfile.cmake" "add_test(mode \"${PROBE}\")\n")
_expect_mode(error_mode_through_ctest "${RUNNER}" "${_bin}/ctest" --test-dir "${WORK}/mode_tests" -V)
# Control (reported, not checked): the probe without the runner shows the mode this test itself inherited.
execute_process(COMMAND "${PROBE}" OUTPUT_VARIABLE _mode_out ERROR_QUIET)
string(STRIP "${_mode_out}" _mode_out)
message(STATUS "job run control_error_mode: without the runner the probe reports '${_mode_out}'")

# 10-12. Chore C23: a compiler server started inside a command stays healthy after the command ends. The probe, copied
# to sccache.exe (an image name the runner spares), starts itself as a server with its own new hidden console, as
# sccache does. The runner used to end that console's host (conhost.exe) with the other leftovers; every child the
# server started afterwards then failed during loader init with 0xC0000142 (2026-12-06: 629 failed compiles).
set(_fake "${WORK}/fakebin")
file(MAKE_DIRECTORY "${_fake}" "${WORK}/server")
file(COPY_FILE "${PROBE}" "${_fake}/sccache.exe")
execute_process(COMMAND "${RUNNER}" "${_fake}/sccache.exe" --spawn-server "${WORK}/server" RESULT_VARIABLE _rc
                OUTPUT_FILE "${WORK}/server.out" ERROR_FILE "${WORK}/server.err")
file(WRITE "${WORK}/server/go" "")
set(_result "")
foreach(_i RANGE 1 60)
    if(EXISTS "${WORK}/server/result")
        file(READ "${WORK}/server/result" _result)
        string(STRIP "${_result}" _result)
        if(NOT _result STREQUAL "")
            break()
        endif()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
endforeach()
if(NOT _rc EQUAL 0 OR NOT _result STREQUAL "0")
    file(READ "${WORK}/server.err" _err)
    message(FATAL_ERROR "job run case 'server_console_kept': a server started under the runner (exit ${_rc}) could not "
                        "start a child after the command ended (child exit '${_result}'; c0000142 = its console host "
                        "was ended)\n${_err}")
endif()
message(STATUS "job run case 'server_console_kept': the server's child exited 0 after the command ended")
# 11. Pre-start: with SCCACHE_DIR set and sccache.exe on PATH, the runner first runs `sccache --start-server` outside
# its job, with SCCACHE_IDLE_TIMEOUT=0, before the command runs (the stand-in records the timeout it saw).
set(_record "${WORK}/prestart.txt")
set(_path_save "$ENV{PATH}")
set(ENV{PATH} "${_fake};$ENV{PATH}")
set(ENV{SCCACHE_DIR} "${WORK}/sccache-dir")
set(ENV{MG_PROBE_RECORD} "${_record}")
set(ENV{MG_JOB_RUN_SCCACHE} "")
set(ENV{MG_JOB_RUN_FULL_SPEED} 0)  # no keeper: the real shared server is never looked up or touched here
file(WRITE "${WORK}/after.cmake" "if(NOT EXISTS \"${_record}\")\n  message(FATAL_ERROR \"no pre-start before the command\")\nendif()\n")
_expect(prestart 0 "${RUNNER}" "${CMAKE_COMMAND}" -P "${WORK}/after.cmake")
file(READ "${_record}" _seen)
string(STRIP "${_seen}" _seen)
if(NOT _seen STREQUAL "idle=0")
    message(FATAL_ERROR "job run case 'prestart': expected one pre-start with SCCACHE_IDLE_TIMEOUT=0, got '${_seen}'")
endif()
# 12. MG_JOB_RUN_SCCACHE=0 turns the pre-start off (the other cases and agents' tests use it).
file(REMOVE "${_record}")
set(ENV{MG_JOB_RUN_SCCACHE} 0)
_expect(prestart_off 0 "${RUNNER}" "${CMAKE_COMMAND}" -E true)
if(EXISTS "${_record}")
    message(FATAL_ERROR "job run case 'prestart_off': the runner pre-started a server although MG_JOB_RUN_SCCACHE=0")
endif()
set(ENV{PATH} "${_path_save}")
unset(ENV{SCCACHE_DIR})
unset(ENV{MG_PROBE_RECORD})
unset(ENV{MG_JOB_RUN_FULL_SPEED})

# 13-15. Chore C26: the tree runs on a private desktop (MgJobRun-<pid>-<ticks>) of the logon session's
# non-interactive window station, with its own desktop heap, so loader-init hard errors (0xC0000142) never reach the
# person's desktop. When it cannot be made the runner says why in one stderr line and the tree runs on the current
# desktop: that path passes too, reported.
function(_desktop_of name)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0 OR NOT out MATCHES "desktop: ([^\r\n]+)")
        message(FATAL_ERROR "job run case '${name}': the probe did not report its desktop (exit ${rc})\n${out}\n${err}")
    endif()
    set(_desk "${CMAKE_MATCH_1}" PARENT_SCOPE)
    set(_derr "${err}" PARENT_SCOPE)
endfunction()
execute_process(COMMAND "${PROBE}" --desktop OUTPUT_VARIABLE _control_desk ERROR_QUIET)
string(STRIP "${_control_desk}" _control_desk)
message(STATUS "job run control_desktop: without the runner the probe reports '${_control_desk}'")
_desktop_of(private_desktop "${RUNNER}" "${PROBE}" --desktop)
if(_derr MATCHES "mg_job_run: no private desktop \\(([^\r\n]*)")
    message(STATUS "job run case 'private_desktop': fallback path, the tree ran on ${_desk}; reason: ${CMAKE_MATCH_1}")
    set(_private OFF)
elseif(_desk MATCHES "^[^ ]+MgJobRun-[0-9]+-[0-9]+ [(]non-interactive[)]$")
    message(STATUS "job run case 'private_desktop': the tree ran on ${_desk}")
    set(_private ON)
else()
    message(FATAL_ERROR "job run case 'private_desktop': neither a private non-interactive desktop nor a stated "
                        "fallback: '${_desk}'\n${_derr}")
endif()
# 14. A nested runner reuses the private station it runs on (no second station, no fallback line).
_desktop_of(nested_desktop "${RUNNER}" "${RUNNER}" "${PROBE}" --desktop)
if(_private AND (NOT _desk MATCHES "MgJobRun-[0-9]+-[0-9]+ [(]non-interactive[)]$" OR _derr MATCHES "no private desktop"))
    message(FATAL_ERROR "job run case 'nested_desktop': expected the outer private station, got '${_desk}'\n${_derr}")
endif()
message(STATUS "job run case 'nested_desktop': ${_desk}")
# 15. MG_JOB_RUN_DESKTOP=0 takes the fallback path: one stated reason, the tree runs where the runner runs.
set(ENV{MG_JOB_RUN_DESKTOP} 0)
_desktop_of(desktop_off "${RUNNER}" "${PROBE}" --desktop)
unset(ENV{MG_JOB_RUN_DESKTOP})
string(REGEX MATCHALL "mg_job_run: no private desktop" _lines "${_derr}")
list(LENGTH _lines _n_lines)
if(NOT _n_lines EQUAL 1 OR NOT _derr MATCHES "MG_JOB_RUN_DESKTOP=0" OR NOT "desktop: ${_desk}" STREQUAL "${_control_desk}")
    message(FATAL_ERROR "job run case 'desktop_off': expected one fallback line and the control desktop "
                        "'${_control_desk}', got '${_desk}'\n${_derr}")
endif()
message(STATUS "job run case 'desktop_off': fallback stated, the tree ran on ${_desk}")

# 16-18. Full speed (2026-12-21): Windows slowed builds and tests while nobody used the screen. Every process under the
# runner, also one started through cmake, is asked to run unthrottled; MG_JOB_RUN_FULL_SPEED=0 leaves them alone.
_expect(full_speed_direct 0 "${RUNNER}" "${PROBE}" --power)
_expect(full_speed_through_cmake 0 "${RUNNER}" "${CMAKE_COMMAND}" -E env MG_PROBE=1 "${PROBE}" --power)
# A gate runs this test under a runner of its own, which already sets every process here: case 18 is then only reported,
# and cases 16, 17 and 19 prove less. A plain ctest run (CI) has no such outer runner and checks all four.
execute_process(COMMAND "${PROBE}" --power RESULT_VARIABLE _outer OUTPUT_VARIABLE _power ERROR_QUIET)
if(_outer EQUAL 0)
    message(STATUS "job run case 'full_speed_off': not checked, a runner above this test already sets full speed")
else()
    set(ENV{MG_JOB_RUN_FULL_SPEED} 0)
    _expect(full_speed_off 1 "${RUNNER}" "${PROBE}" --power)
    unset(ENV{MG_JOB_RUN_FULL_SPEED})
endif()
# 19. A compiler server already running outside any runner: the next runner with SCCACHE_DIR set finds it by its port
# and starts one keeper, so the server's later children run at full speed. The runner is a copy in its own folder,
# because the keeper's copy (job-run-server.exe) lies beside it.
set(_dir "${WORK}/fast")
file(MAKE_DIRECTORY "${_dir}")
file(COPY_FILE "${RUNNER}" "${_dir}/runner.exe")
set(ENV{MG_PROBE_LISTEN} 1)
_expect(server_started 0 "${_fake}/sccache.exe" --spawn-server "${_dir}")
unset(ENV{MG_PROBE_LISTEN})
file(READ "${_dir}/port" _port)
string(STRIP "${_port}" _port)
if(NOT _port MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "job run case 'server_full_speed': the stand-in server has no port ('${_port}')")
endif()
set(ENV{PATH} "${_fake};${_path_save}")
set(ENV{SCCACHE_DIR} "${WORK}/sccache-dir")
set(ENV{SCCACHE_SERVER_PORT} "${_port}")
set(ENV{MG_JOB_RUN_SCCACHE} "")
execute_process(COMMAND "${_dir}/runner.exe" "${CMAKE_COMMAND}" -E true RESULT_VARIABLE _rc ERROR_VARIABLE _err)
set(ENV{MG_JOB_RUN_SCCACHE} 0)
set(ENV{PATH} "${_path_save}")
unset(ENV{SCCACHE_DIR})
unset(ENV{SCCACHE_SERVER_PORT})
file(WRITE "${_dir}/go" "")
set(_result "")
foreach(_i RANGE 1 60)
    if(EXISTS "${_dir}/result")
        file(READ "${_dir}/result" _result)
        string(STRIP "${_result}" _result)
        if(NOT _result STREQUAL "")
            break()
        endif()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
endforeach()
if(NOT _rc EQUAL 0 OR NOT _result STREQUAL "0")
    message(FATAL_ERROR "job run case 'server_full_speed': the server's child was not set to full speed "
                        "(runner exit ${_rc}, child exit '${_result}')\n${_err}")
endif()
message(STATUS "job run case 'server_full_speed': a child of the running server got full speed")
# The keeper ends with its server: its program file can be deleted then.
foreach(_i RANGE 1 20)
    file(REMOVE "${_dir}/job-run-server.exe")
    if(NOT EXISTS "${_dir}/job-run-server.exe")
        break()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
endforeach()
if(EXISTS "${_dir}/job-run-server.exe")
    message(FATAL_ERROR "job run case 'server_full_speed': the keeper outlived its server")
endif()

foreach(name runner_killed wrapper_killed leftover_ended)
    if(EXISTS "${WORK}/${name}.marker")
        file(READ "${WORK}/${name}.out" out)
        file(READ "${WORK}/${name}.err" err)
        message(FATAL_ERROR "job run case '${name}': an orphaned process outlived the kill and wrote its marker\n"
                            "${out}\n${err}")
    endif()
endforeach()
foreach(name control_no_runner control_leftover)
    if(EXISTS "${WORK}/${name}.marker")
        message(STATUS "job run ${name}: without the runner the orphan survived (the defect the runner fixes)")
    else()
        message(STATUS "job run ${name}: without the runner no orphan survived on this host")
    endif()
endforeach()
message(STATUS "job run: OK (20 cases)")
