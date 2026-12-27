# governance.build_token: the machine-wide build token wrapper (cmake/build_token.cmake, owner approval C 2026-12-05).
# The cases are split into three CTest tests, because one took 517 s of its 600 s under load (2026-12-25). PART names the
# one to run: `basics` (cases 1-16), `pools` (17-34) or `reserve` (35-54). Each case stands in exactly one branch of the
# one if() below, and tests/governance/CMakeLists.txt registers each part with its own count of results. Every part
# checks this itself: see "No case is lost".
# Inputs: PART, ROOT (source dir), WORK (scratch dir, one per part), RUNNER (this build's mg_job_run; Windows). Uses its
# own TOKEN_DIR so it never touches the real tokens.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
# Chore C25: the wrappers below run their commands under this build's runner (MG_JOB_RUNNER), not one the lookup finds
# by build-tree name: CI builds in build/windows-msvc-ci-ninja, so the lookup found nothing there and the fail-closed
# rule of chore C17 refused case 1. The rule itself stays checked by case 16 (an explicit missing runner is refused).
# No case may start or touch the real shared sccache server (chore C23).
if(DEFINED RUNNER AND NOT RUNNER STREQUAL "")
    set(ENV{MG_JOB_RUNNER} "${RUNNER}")
endif()
set(ENV{MG_JOB_RUN_SCCACHE} 0)
set(_wrap "${ROOT}/cmake/build_token.cmake")
set(_dir "${WORK}/tokens")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${_dir}")

# Every case ends in _passed, through _case or directly: the name is kept for the count at the end of this file.
function(_passed name text)
    message(STATUS "build_token case '${name}': ${text}")
    set_property(GLOBAL APPEND PROPERTY _ran "${name}")
endfunction()
function(_case name expect)
    # _case_cwd, when set by the caller, is the folder the command starts in (cases 35-48).
    set(cwd "")
    if(NOT "${_case_cwd}" STREQUAL "")
        set(cwd WORKING_DIRECTORY "${_case_cwd}")
    endif()
    execute_process(COMMAND ${ARGN} ${cwd} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc STREQUAL "${expect}")
        message(FATAL_ERROR "build_token case '${name}': expected exit ${expect}, got ${rc}\n${out}\n${err}")
    endif()
    _passed(${name} "exit ${rc} as expected")
endfunction()

# No case is lost: read this file and refuse, before anything runs, a case that stands outside the parts and a part that
# is not registered. After the run, every case written in this part must have reported.
set(_registrations "${ROOT}/tests/governance/CMakeLists.txt")
file(READ "${CMAKE_CURRENT_LIST_FILE}" _text)
file(READ "${_registrations}" _registered)
# In file order: the start of each part, the end of the last one, and each case.
string(REGEX MATCHALL
       "\n(if|elseif)[(]PART STREQUAL \"[a-z]+\"|\nendif[(][)]  # end of the parts|\n *_(case|passed)[(][a-zA-Z0-9_\${}]+"
       _marks "${_text}")
set(_in "")
set(_written "")
set(_parts "")
foreach(_mark IN LISTS _marks)
    if(_mark MATCHES "PART STREQUAL \"([a-z]+)")
        set(_in "${CMAKE_MATCH_1}")
        list(APPEND _parts ${_in})
        string(FIND "${_registered}" "-DPART=${_in}\"" _at)
        if(_at EQUAL -1)
            message(FATAL_ERROR "build token parts: '${_in}' is not registered in ${_registrations}; its cases would never run")
        endif()
    elseif(_mark MATCHES "end of the parts")
        set(_in "")
    else()
        string(REGEX REPLACE "^[^(]*[(]" "" _name "${_mark}")
        if(_name STREQUAL "\${name}")
            continue()  # inside _case itself
        elseif(_in STREQUAL "")
            message(FATAL_ERROR "build token parts: case '${_name}' belongs to no part")
        elseif(_in STREQUAL "${PART}")
            list(APPEND _written "${_name}")
        endif()
    endif()
endforeach()
if(NOT PART IN_LIST _parts)
    message(FATAL_ERROR "build token parts: PART must be one of ${_parts}, got '${PART}'")
endif()

# Wrapped commands used by more than one part. gate_hold.cmake stands in for a gate: it holds gate.lock (as
# cmake/gate.cmake does) and runs its command. _w: build pool, _wt: test pool; _try and _tryt do not wait.
file(WRITE "${WORK}/gate_hold.cmake" [=[
file(LOCK "${TOKEN_DIR}/gate.lock" GUARD PROCESS TIMEOUT 0 RESULT_VARIABLE r)
if(NOT r STREQUAL "0")
    message(FATAL_ERROR "gate_hold: gate.lock not free: ${r}")
endif()
set(_cmd "")
set(_seen FALSE)
math(EXPR _last "${CMAKE_ARGC} - 1")
foreach(i RANGE 0 ${_last})
    if(_seen)
        list(APPEND _cmd "${CMAKE_ARGV${i}}")
    elseif("${CMAKE_ARGV${i}}" STREQUAL "--")
        set(_seen TRUE)
    endif()
endforeach()
execute_process(COMMAND ${_cmd} RESULT_VARIABLE rc)
cmake_language(EXIT ${rc})
]=])
set(_w "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --)
set(_try "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DMODE=try -P "${_wrap}" --)
set(_hold "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${WORK}/gate_hold.cmake" --)
set(_wt "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=test -P "${_wrap}" --)
set(_tryt "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=test -DMODE=try -P "${_wrap}" --)

if(PART STREQUAL "basics")
# 1. A command that succeeds passes its exit code 0 through.
_case(success 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 2. A failing command's exit code is passed through, not swallowed.
_case(failure 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" -- "${CMAKE_COMMAND}" -E false)
# 3. With one slot held by an outer wrapper, an inner try-mode wrapper gets exit 2 (busy) and the outer returns it.
_case(busy_try 2 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 4. With two slots, the inner wrapper gets the second token and runs.
_case(second_slot 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=2 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=2 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 5. Wait mode gives up with exit 3 after MAX_WAIT when the only slot stays taken.
_case(wait_timeout 3 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMAX_WAIT=0 -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 6. The token is released when the holder exits: a fresh try-mode run succeeds afterwards.
_case(released 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 7. No command is a usage error.
_case(no_command 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}")
# 8-12. A command text that starts a bare batch file with `start` (the token leak, chore 2026-12-06) is refused with
# exit 4 before a token is taken (case 9: the only slot is held, yet the answer is 4, not 2). The command never runs
# (cmake -E echo stands in). `start ... cmd /c <file>.cmd` and `start` of a program run unchanged.
_case(start_bare_cmd 4 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "start /belownormal /wait /b slot2-build.cmd & call exit %^errorlevel%")
_case(start_bare_bat_before_token 4 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMODE=try -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "START \"\" /B \"C:/a b/Build.BAT\"")
_case(start_cmd_c_ok 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "start /belownormal /wait /b cmd /c slot2-build.cmd & call exit %^errorlevel%")
_case(start_program_ok 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "start /belownormal /wait /b cmake --build --preset agent-ninja-release")
_case(cmd_without_start_ok 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E echo "call slot2-build.cmd")
# 13-15. Gate share (chore C12): while a gate holds gate.lock, agents get only GATE_SLOTS (default 4) of the 6 build
# tokens when no critical-path folder is named. Four nested wrappers under the stand-in gate take tokens 1-4; a fifth in
# try mode then gets exit 2 and says why (gate held, no owner: 4 builds for the others).
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_BUILD_TOKEN_GATE_SLOTS ${_hold} ${_w} ${_w} ${_w} ${_w} ${_try}
                        "${CMAKE_COMMAND}" -E true
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "gate running: agents limited to 4 tokens")
    message(FATAL_ERROR "build_token case 'gate_share_busy': expected exit 2 and the gate message, got ${_rc}
${_out}
${_err}")
endif()
_passed(gate_share_busy "exit 2 with the gate message as expected")
# 14. With the gate gone, all 6 build tokens are open: five wrappers hold tokens 1-5 and a sixth gets token 6.
_case(gate_released_token6 0 ${_w} ${_w} ${_w} ${_w} ${_w} ${_try} "${CMAKE_COMMAND}" -E true)
# 15. MG_BUILD_TOKEN_GATE_SLOTS widens the gate share: with 5, the fifth wrapper runs under the gate.
_case(gate_share_env 0 "${CMAKE_COMMAND}" -E env MG_BUILD_TOKEN_GATE_SLOTS=5 ${_hold} ${_w} ${_w} ${_w} ${_w} ${_try}
      "${CMAKE_COMMAND}" -E true)
# 15b. Lead fix 2026-12-16: the gate probe leaves no handle on gate.lock in a token holder. With SLOTS=2 and a gate
# share of 1, a wrapper holding token 1 (after its probe) runs a stand-in gate, which must be able to take gate.lock,
# and then a second wrapper in try mode, which must see no gate and get token 2.
set(_w2 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=2 -DGATE_SLOTS=1 -P "${_wrap}" --)
set(_try2 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=2 -DGATE_SLOTS=1 -DMODE=try -P "${_wrap}" --)
_case(probe_leaves_gate_free 0 ${_w2} ${_hold} "${CMAKE_COMMAND}" -E true)
_case(probe_no_phantom_gate 0 ${_w2} ${_try2} "${CMAKE_COMMAND}" -E true)
# 15c. The same from two separate processes at once: a wrapper that probed holds token 1 while it sleeps 4 s, and a
# second process probes 1 s later; it must see no gate and get token 2 (a leaked gate.lock handle would cap it at 1).
file(WRITE "${WORK}/late_try.cmake" [=[
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${TOKEN_DIR} -DSLOTS=2 -DGATE_SLOTS=1 -DMODE=try -P "${WRAP}" --
                        "${CMAKE_COMMAND}" -E true RESULT_VARIABLE rc)
cmake_language(EXIT ${rc})
]=])
# The holder runs inside a script that keeps the wrapper's stdout to itself and repeats it on stderr: the two commands
# form a pipeline, and the late process exits before the holder prints its release line, so on Linux and macOS a direct
# write into the closed pipe ends the holder with SIGPIPE.
file(WRITE "${WORK}/hold_sleep.cmake" [=[
execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${TOKEN_DIR} -DSLOTS=2 -DGATE_SLOTS=1 -P "${WRAP}" --
                        "${CMAKE_COMMAND}" -E sleep 4 RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}${err}")
cmake_language(EXIT ${rc})
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} "-DWRAP=${_wrap}" -P "${WORK}/hold_sleep.cmake"
                COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} "-DWRAP=${_wrap}" -P "${WORK}/late_try.cmake"
                RESULTS_VARIABLE _rcs OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rcs STREQUAL "0;0")
    message(FATAL_ERROR "build_token case 'probe_concurrent_no_gate': expected exits 0;0, got ${_rcs}\n${_out}\n${_err}")
endif()
_passed(probe_concurrent_no_gate "exits 0;0 as expected")
# 16. Chore C17: on Windows a missing job runner is refused (exit 1), never run unwrapped, because unwrapped
# children show a modal 0xC0000142 dialog on every failed start. JOB_RUNNER=OFF still runs the command on purpose.
if(CMAKE_HOST_WIN32)
    _case(runner_missing 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} "-DJOB_RUNNER=${WORK}/no-such-runner.exe" -P "${_wrap}" --
          "${CMAKE_COMMAND}" -E true)
    _case(runner_off 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DJOB_RUNNER=OFF -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
else()
    _passed(runner_missing "not Windows: no runner needed")
    _passed(runner_off "not Windows: no runner needed")
endif()
elseif(PART STREQUAL "pools")
# 17-24. Pools (owner 2026-12-07: build tokens plus 3 test tokens; 6 build tokens since 2026-12-20): -DPOOL=test is a separate pool (test-N.lock, 3 tokens,
# gate share 2 from MG_TEST_TOKEN_GATE_SLOTS). The pools never block each other; gate.lock limits both.
# 17. A held test pool does not block a build: test-1 (the only test slot) is held, a one-slot build try still runs.
_case(test_held_build_runs 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=test -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 18. A held build pool does not block a test run.
_case(build_held_test_runs 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=test -DSLOTS=1 -DMODE=try -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 19. The build-pool limit (6) holds with test tokens taken: three test runs and six builds held, a seventh is busy.
execute_process(COMMAND ${_wt} ${_wt} ${_wt} ${_w} ${_w} ${_w} ${_w} ${_w} ${_w} ${_try} "${CMAKE_COMMAND}" -E true
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "all 6 tokens are taken")
    message(FATAL_ERROR "build_token case 'build_limit_holds': expected exit 2 and 'all 6 tokens are taken', got ${_rc}
${_out}
${_err}")
endif()
_passed(build_limit_holds "exit 2 as expected (6 build tokens)")
# 20. The test-pool limit holds: three test runs held, a fourth is busy with the test-token message.
execute_process(COMMAND ${_wt} ${_wt} ${_wt} ${_tryt} "${CMAKE_COMMAND}" -E true
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "all 3 test tokens are taken")
    message(FATAL_ERROR "build_token case 'test_limit_holds': expected exit 2 and the test-token message, got ${_rc}
${_out}
${_err}")
endif()
_passed(test_limit_holds "exit 2 with the test-token message as expected")
# 21. gate.lock limits the test pool to 2: under a gate, two test runs held, a third is busy and says why.
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_TEST_TOKEN_GATE_SLOTS ${_hold} ${_wt} ${_wt} ${_tryt}
                        "${CMAKE_COMMAND}" -E true
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "gate running: agents limited to 2 test tokens")
    message(FATAL_ERROR "build_token case 'gate_limits_test_pool': expected exit 2 and the gate message, got ${_rc}
${_out}
${_err}")
endif()
_passed(gate_limits_test_pool "exit 2 with the gate message as expected")
# 22. MG_TEST_TOKEN_GATE_SLOTS widens the test gate share: with 3, the third test run goes ahead under the gate.
_case(test_gate_share_env 0 "${CMAKE_COMMAND}" -E env MG_TEST_TOKEN_GATE_SLOTS=3 ${_hold} ${_wt} ${_wt} ${_tryt}
      "${CMAKE_COMMAND}" -E true)
# 23. No preemption in either pool: holders of build token 5 and test token 3 started before the gate keep running
# under it; new requests in both pools are busy (exit 2 from the innermost) and every holder ends normally.
_case(no_preempt_build 2 "${CMAKE_COMMAND}" -E env --unset=MG_BUILD_TOKEN_GATE_SLOTS
      ${_w} ${_w} ${_w} ${_w} ${_w} ${_hold} ${_try} "${CMAKE_COMMAND}" -E true)
_case(no_preempt_test 2 "${CMAKE_COMMAND}" -E env --unset=MG_TEST_TOKEN_GATE_SLOTS
      ${_wt} ${_wt} ${_wt} ${_hold} ${_tryt} "${CMAKE_COMMAND}" -E true)
# 24. An unknown pool is a usage error, before any token is taken.
_case(bad_pool 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=deploy -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
if(NOT EXISTS "${_dir}/test-1.lock" OR EXISTS "${_dir}/token-7.lock")
    message(FATAL_ERROR "build_token pools: expected test-1.lock and no token-7.lock in ${_dir}")
endif()
# 25. gate.owner (cmake/gate.cmake) names the gate in the busy message while gate.lock is held.
file(WRITE "${_dir}/gate.owner" "run MG-000 at abc123, started 2026-12-07T18:00:00Z, repo planted
")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_BUILD_TOKEN_GATE_SLOTS ${_hold} ${_w} ${_w} ${_w} ${_w} ${_try}
                        "${CMAKE_COMMAND}" -E true
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
file(REMOVE "${_dir}/gate.owner")
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "[(]gate: run MG-000 at abc123, started 2026-12-07T18:00:00Z")
    message(FATAL_ERROR "build_token case 'gate_owner_named': expected exit 2 naming the gate, got ${_rc}
${_out}
${_err}")
endif()
_passed(gate_owner_named "exit 2 naming the gate as expected")
# 26-30. Quick pool (owner 2026-12-10, "Yes, add it"): -DPOOL=quick, 2 tokens (quick-N.lock), not reduced by gate.lock,
# each command stopped after QUICK_LIMIT seconds (default and maximum 900) with exit 124.
set(_wq "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=quick -P "${_wrap}" --)
set(_tryq "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=quick -DMODE=try -P "${_wrap}" --)
# 26. Independent of the other pools: all 6 build and 3 test tokens held, a quick run still goes ahead.
_case(quick_independent 0 ${_w} ${_w} ${_w} ${_w} ${_w} ${_w} ${_wt} ${_wt} ${_wt} ${_tryq} "${CMAKE_COMMAND}" -E true)
# 27. The quick limit holds: two quick runs held, a third is busy with the quick-token message.
execute_process(COMMAND ${_wq} ${_wq} ${_tryq} "${CMAKE_COMMAND}" -E true
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "all 2 quick tokens are taken")
    message(FATAL_ERROR "build_token case 'quick_limit_holds': expected exit 2 and the quick-token message, got ${_rc}
${_out}
${_err}")
endif()
_passed(quick_limit_holds "exit 2 with the quick-token message as expected")
# 28. gate.lock does not reduce the quick pool: under a gate, both quick tokens are taken and the command runs.
_case(quick_not_gated 0 "${CMAKE_COMMAND}" -E env --unset=MG_BUILD_TOKEN_GATE_SLOTS --unset=MG_TEST_TOKEN_GATE_SLOTS
      ${_hold} ${_wq} ${_tryq} "${CMAKE_COMMAND}" -E true)
# 29. The time limit is enforced: a command longer than QUICK_LIMIT is stopped, exit 124, the message says why, and the
# token is free again afterwards.
execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=quick -DQUICK_LIMIT=2 -P "${_wrap}" --
                        "${CMAKE_COMMAND}" -E sleep 30
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "124" OR NOT _out MATCHES "quick pool limit: the command ran longer than 2 s")
    message(FATAL_ERROR "build_token case 'quick_time_limit': expected exit 124 and the limit message, got ${_rc}
${_out}
${_err}")
endif()
_passed(quick_time_limit "exit 124 with the limit message as expected")
_case(quick_released_after_limit 0 ${_tryq} ${_tryq} "${CMAKE_COMMAND}" -E true)
# 30. The limit cannot be raised above 900 s (or set to nonsense): usage error before any token is taken.
_case(quick_limit_too_high 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=quick -DQUICK_LIMIT=901 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E true)
_case(quick_limit_bad 1 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=quick -DQUICK_LIMIT=0 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -E true)
# 31-34. Quiet stretch: while TOKEN_DIR/QUIET exists nothing new starts in any pool, running commands go on, and the
# message says why and since when.
file(WRITE "${_dir}/QUIET" "timing entries, planted\n")
foreach(_pool IN ITEMS build test quick)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DPOOL=${_pool} -DMODE=try -P "${_wrap}" --
                            "${CMAKE_COMMAND}" -E echo MUST-NOT-RUN
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    if(NOT _rc STREQUAL "2" OR _out MATCHES "MUST-NOT-RUN" OR _out MATCHES "older than 4 hours"
       OR NOT _out MATCHES "quiet stretch since 20[0-9-]+ [0-9:]+: .*[(]timing entries, planted[)]")
        message(FATAL_ERROR "build_token case 'quiet_try_${_pool}': expected exit 2 and the quiet message, got ${_rc}
${_out}
${_err}")
    endif()
    _passed(quiet_try_${_pool} "exit 2 with the quiet message as expected")
endforeach()
# 32. Wait mode gives up after MAX_WAIT as usual.
_case(quiet_wait_timeout 3 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DMAX_WAIT=0 -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
# 33. An old file is still obeyed, and the message says that it is old. Instead of moving the file's time back (which
# needs a shell), the wrapper's clock is moved 5 hours ahead: string(TIMESTAMP) honours SOURCE_DATE_EPOCH, while the
# file's own time (file(TIMESTAMP)) stays real.
file(TIMESTAMP "${_dir}/QUIET" _quiet_mtime "%s" UTC)
math(EXPR _five_hours_later "${_quiet_mtime} + 5 * 3600")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env SOURCE_DATE_EPOCH=${_five_hours_later} ${_try} "${CMAKE_COMMAND}" -E true
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
file(REMOVE "${_dir}/QUIET")
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "older than 4 hours")
    message(FATAL_ERROR "build_token case 'quiet_old': expected exit 2 and the age remark, got ${_rc}
${_out}
${_err}")
endif()
_passed(quiet_old "exit 2 with the age remark as expected")
# 34. A running command is not stopped when the file appears, and without the file everything starts again.
_case(quiet_running_goes_on 0 ${_w} "${CMAKE_COMMAND}" -E touch "${_dir}/QUIET")
file(REMOVE "${_dir}/QUIET")
_case(quiet_over 0 ${_try} "${CMAKE_COMMAND}" -E true)
elseif(PART STREQUAL "reserve")
# 35-42. Reserved critical-path token: critical.owner names a folder; build token 6 is kept for commands started in it
# or below it. The planted folders sit beside the token folder, as the slots sit beside build-tokens.
foreach(_folder slot-1 perf-gs/sub/dir perf-gs2 integ-1218)
    file(MAKE_DIRECTORY "${WORK}/${_folder}")
endforeach()
set(_chdir_owner "${CMAKE_COMMAND}" -E chdir "${WORK}/perf-gs")
file(WRITE "${_dir}/critical.owner" "${WORK}/perf-gs\nnamed by the lead, planted\n")
set(_case_cwd "${WORK}/slot-1")
# 35. With outsiders holding tokens 1-5, another outsider cannot take token 6; the message says it is reserved.
execute_process(COMMAND ${_w} ${_w} ${_w} ${_w} ${_w} ${_try} "${CMAKE_COMMAND}" -E true WORKING_DIRECTORY "${_case_cwd}"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "is reserved for the critical path")
    message(FATAL_ERROR "build_token case 'critical_refused_outsider': expected exit 2 and the reserve message, got ${_rc}
${_out}
${_err}")
endif()
_passed(critical_refused_outsider "exit 2 with the reserve message as expected")
# 36. The owner's folder gets token 6 with tokens 1-5 held by outsiders.
_case(critical_served_owner 0 ${_w} ${_w} ${_w} ${_w} ${_w} ${_chdir_owner} ${_try} "${CMAKE_COMMAND}" -E true)
# 37. So does a folder inside it.
_case(critical_served_subfolder 0 ${_w} ${_w} ${_w} ${_w} ${_w} "${CMAKE_COMMAND}" -E chdir "${WORK}/perf-gs/sub/dir" ${_try}
      "${CMAKE_COMMAND}" -E true)
# 38. A folder whose name only starts with the owner's (perf-gs2) is an outsider.
_case(critical_boundary_refused 2 ${_w} ${_w} ${_w} ${_w} ${_w} "${CMAKE_COMMAND}" -E chdir "${WORK}/perf-gs2" ${_try}
      "${CMAKE_COMMAND}" -E true)
# 39. While a gate runs with an owner named, outsiders get tokens 1-3 and the owner may still take token 6: 4 builds in total.
_case(critical_under_gate 0 "${CMAKE_COMMAND}" -E env --unset=MG_BUILD_TOKEN_GATE_SLOTS
      ${_hold} ${_w} ${_w} ${_w} ${_chdir_owner} ${_try} "${CMAKE_COMMAND}" -E true)
# 39b. With the owner named, a gate gives outsiders only tokens 1-3: a fourth outsider is busy and the message says 3.
execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=MG_BUILD_TOKEN_GATE_SLOTS ${_hold} ${_w} ${_w} ${_w} ${_try}
                        "${CMAKE_COMMAND}" -E true
                WORKING_DIRECTORY "${_case_cwd}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc STREQUAL "2" OR NOT _out MATCHES "gate running: agents limited to 3 tokens")
    message(FATAL_ERROR "build_token case 'critical_gate_others_3': expected exit 2 and the gate message, got ${_rc}
${_out}
${_err}")
endif()
_passed(critical_gate_others_3 "exit 2 with the gate message as expected")
# 40-42. Nothing is reserved without the file, with an empty file, or when the named folder does not exist: an
# outsider takes token 6 as before.
file(REMOVE "${_dir}/critical.owner")
_case(critical_no_owner 0 ${_w} ${_w} ${_w} ${_w} ${_w} ${_try} "${CMAKE_COMMAND}" -E true)
file(WRITE "${_dir}/critical.owner" "")
_case(critical_empty_file 0 ${_w} ${_w} ${_w} ${_w} ${_w} ${_try} "${CMAKE_COMMAND}" -E true)
file(WRITE "${_dir}/critical.owner" "${WORK}/no-such-folder\n")
_case(critical_missing_folder 0 ${_w} ${_w} ${_w} ${_w} ${_w} ${_try} "${CMAKE_COMMAND}" -E true)
file(REMOVE "${_dir}/critical.owner")
# 43-47. Full builds refused: `cmake --build` without --target or -t exits 5 before a token is taken, except in an
# integ-* folder from MG_SHARED_CACHE_FOLDERS or a perf-* folder. `cmake -E true --build ...` stands in for a build: its
# program is cmake and it has a --build argument, but it builds nothing and exits 0 when allowed.
_case(full_build_refused_slot 5 ${_try} "${CMAKE_COMMAND}" -E true --build --preset agent-ninja-release)
_case(full_build_target_ok 0 ${_try} "${CMAKE_COMMAND}" -E true --build --preset agent-ninja-release --target mg_ledger)
_case(full_build_t_ok 0 ${_try} "${CMAKE_COMMAND}" -E true --build --preset agent-ninja-release -t mg_ledger)
set(_case_cwd "${WORK}/integ-1218")
_case(full_build_integ_ok 0 ${_try} "${CMAKE_COMMAND}" -E true --build --preset agent-ninja-release)
set(_case_cwd "${WORK}/perf-gs")
_case(full_build_perf_ok 0 ${_try} "${CMAKE_COMMAND}" -E true --build --preset agent-ninja-release)
set(_case_cwd "")
# 49. Every argument arrives whole: with semicolons, empty, with a backslash at its end, or with an open bracket. Until
# 2026-12-22 `-DTARGETS=a;b` arrived as two arguments, so only target a was built, without a message. args.cmake prints
# one line per argument it receives.
file(WRITE "${WORK}/args.cmake" [=[
math(EXPR last "${CMAKE_ARGC} - 1")
foreach(i RANGE 4 ${last})
    message("arg <${CMAKE_ARGV${i}}>")
endforeach()
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
                        "${CMAKE_COMMAND}" -P "${WORK}/args.cmake" -- "-DTARGETS=a;b" "" "C:\\dir\\" "x[1;2" "last one"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
string(REPLACE "\r" "" _err "${_err}")
string(FIND "${_err}" "arg <-DTARGETS=a;b>\narg <>\narg <C:\\dir\\>\narg <x[1;2>\narg <last one>\n" _at)
if(NOT _rc STREQUAL "0" OR _at EQUAL -1)
    message(FATAL_ERROR "build_token case 'arguments_whole': expected exit 0 and five unchanged arguments, got ${_rc}
${_out}
${_err}")
endif()
_passed(arguments_whole "five arguments arrived unchanged")
# 50-51. MG-4425: while the command runs, token-1.owner holds the folder it was started in and the command; afterwards
# the record is gone, also when the command fails. record.cmake prints the record while it is the wrapped command.
file(WRITE "${WORK}/record.cmake" [=[
file(READ "${TOKEN_DIR}/token-1.owner" text)
message("record <${text}>")
if(FAIL)
    message(FATAL_ERROR "planted failure")
endif()
]=])
foreach(_fail OFF ON)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -P "${_wrap}" --
                            "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DFAIL=${_fail} -P "${WORK}/record.cmake"
                    WORKING_DIRECTORY "${WORK}/perf-gs/sub/dir" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    string(REPLACE "\r" "" _err "${_err}")
    set(_want 0)
    if(_fail)
        set(_want 1)
    endif()
    string(FIND "${_err}" "record <${WORK}/perf-gs/sub/dir\n" _at)
    if(NOT _rc STREQUAL "${_want}" OR _at EQUAL -1 OR NOT _err MATCHES "dir\n[^\n]*-P [^\n]*/record.cmake\n>"
       OR EXISTS "${_dir}/token-1.owner")
        message(FATAL_ERROR "build_token case 'record_fail_${_fail}': expected exit ${_want}, a record with the folder and "
                            "the command, and no record afterwards; got ${_rc}\n${_out}\n${_err}")
    endif()
    _passed(record_fail_${_fail} "record there during the command and gone afterwards")
endforeach()
# 52-54. Wait record (B15.5): a wait-mode caller that waited appends one line to waits.log (end time, pool, seconds,
# taken or timeout, folder, reason); one that got a token at once writes nothing. Each case has its own token folder.
function(_wait_lines dir out)
    set(lines "")
    if(EXISTS "${dir}/waits.log")
        file(STRINGS "${dir}/waits.log" lines)
    endif()
    set(${out} "${lines}" PARENT_SCOPE)
endfunction()
# 52. No wait, no line.
set(_wd "${WORK}/waits-none")
file(MAKE_DIRECTORY "${_wd}")
_case(wait_record_none 0 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_wd} -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
_wait_lines("${_wd}" _l)
if(NOT _l STREQUAL "")
    message(FATAL_ERROR "build_token case 'wait_record_none': expected no waits.log line, got <${_l}>")
endif()
# 53. Two one-slot callers start at once and one holds the token for 4 s: whichever comes second waits, gets the
# token and writes one "taken" line with at least 1 s.
set(_wd "${WORK}/waits-taken")
file(MAKE_DIRECTORY "${_wd}")
# The commands form a pipe. The first one writes nothing into it: off Windows a write after the second has ended would
# kill it (SIGPIPE).
file(WRITE "${_wd}.cmake" "execute_process(COMMAND \"${CMAKE_COMMAND}\" \"-DTOKEN_DIR=${_wd}\" -DSLOTS=1 -P \"${_wrap}\" -- "
     "\"${CMAKE_COMMAND}\" -E sleep 4 OUTPUT_QUIET RESULT_VARIABLE r)\nif(NOT r STREQUAL \"0\")\n  message(FATAL_ERROR \"exit \${r}\")\nendif()\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -P "${_wd}.cmake"
                COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${_wd} -DSLOTS=1 -P "${_wrap}" -- "${CMAKE_COMMAND}" -E sleep 4
                RESULTS_VARIABLE _rcs OUTPUT_QUIET ERROR_VARIABLE _err)
_wait_lines("${_wd}" _l)
list(LENGTH _l _n)
if(NOT _rcs STREQUAL "0;0" OR NOT _n EQUAL 1 OR NOT _l MATCHES "^[0-9T:-]+Z\tbuild\t[1-9][0-9]*\ttaken\t[^\t]+\tall 1 tokens are taken$")
    message(FATAL_ERROR "build_token case 'wait_record_taken': expected exits 0;0 and one taken line, got <${_rcs}> "
                        "<${_l}>\n${_err}")
endif()
_passed(wait_record_taken "one line <${_l}>")
# 54. A caller that gives up after MAX_WAIT writes one "timeout" line; the holder, which did not wait, writes none.
set(_wd "${WORK}/waits-timeout")
file(MAKE_DIRECTORY "${_wd}")
_case(wait_record_timeout 3 "${CMAKE_COMMAND}" -DTOKEN_DIR=${_wd} -DSLOTS=1 -P "${_wrap}" --
      "${CMAKE_COMMAND}" -DTOKEN_DIR=${_wd} -DSLOTS=1 -DMAX_WAIT=15 -P "${_wrap}" -- "${CMAKE_COMMAND}" -E true)
_wait_lines("${_wd}" _l)
list(LENGTH _l _n)
if(NOT _n EQUAL 1 OR NOT _l MATCHES "\tbuild\t(1[5-9]|[2-9][0-9])\ttimeout\t")
    message(FATAL_ERROR "build_token case 'wait_record_timeout': expected one timeout line of 15 s or more, got <${_l}>")
endif()
_passed(wait_record_timeout "one line <${_l}>")
endif()  # end of the parts

get_property(_ran GLOBAL PROPERTY _ran)
foreach(_name IN LISTS _written)
    string(REGEX REPLACE "[$][{][a-z_]+[}]" "[A-Za-z]+" _pattern "${_name}")  # a case in a loop has a variable in its name
    set(_hits ${_ran})
    list(FILTER _hits INCLUDE REGEX "^${_pattern}$")
    if(_hits STREQUAL "")
        message(FATAL_ERROR "build token parts: case '${_name}' is written in part ${PART} but did not run")
    endif()
endforeach()
list(REMOVE_DUPLICATES _ran)  # some cases check twice: the exit code, then the record
list(LENGTH _ran _count)
message(STATUS "build token: OK (${PART}, ${_count} results)")
