# Machine-wide build token (owner 2026-12-05, throughput approval C).
#
# Up to 7 agents may run at once, but at most SLOTS (default 4) of them may run a `cmake --build` at the same time, and
# at most 3 a `ctest` run (POOL=test, below), plus 2 short runs in the quick pool (POOL=quick, below). An agent runs those commands through this wrapper:
#
#   cmake [-DPOOL=build|test|quick] [-DQUICK_LIMIT=900] [-DSLOTS=4] [-DGATE_SLOTS=3] [-DMODE=wait|try] [-DMAX_WAIT=1800] [-DTOKEN_DIR=<dir>] -P cmake/build_token.cmake -- <command> [args...]
#
# The wrapper takes one of SLOTS token files with file(LOCK ... GUARD PROCESS), runs the command with its output
# passed through, and exits with the command's exit code. The operating system releases the lock when this process
# ends, so a killed or crashed agent never leaves a stale token behind.
#
# MODE=wait (default) retries every 15 s for at most MAX_WAIT seconds and exits 3 if no token came free.
# MODE=try returns 2 at once when every token is taken, so the agent can do Spec Kit work and try again later.
# Gates do not take a token: they keep priority (owner 2026-12-03/05).
# Gate share (chore C12): a running gate holds <TOKEN_DIR>/gate.lock (cmake/gate.cmake). While it does, agents may take
# only tokens 1..GATE_SLOTS (-DGATE_SLOTS, else MG_BUILD_TOKEN_GATE_SLOTS, default 3); the wait and try messages say
# "gate running: agents limited to N tokens". The gate never waits, and a holder of a higher token keeps it until its
# command ends (no preemption); once the gate ends all SLOTS tokens are open again.
#
# Below-normal priority (agents, CLAUDE.md slot rules) and batch files (lead chore 2026-12-06): the token is held until
# the wrapped command's process ends. `start /b <file>.cmd` hands a batch file to a new command interpreter that does
# not end when the batch file does, so the wrapper never returned and its token leaked until the agent was killed.
# Run a batch file through `cmd /c` inside start:
#
#   cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmd /c <file>.cmd & call exit %^errorlevel%"
#
# (from Git Bash; `//c` is bash's escape for `/c`). The wrapper refuses, with exit 4 and before taking a token, a command
# whose text starts a bare .cmd or .bat file with `start` (no `cmd /c` between them). Commands without `start`, and
# `start` of a program such as cmake or ctest, run unchanged.
#
# Orphans (chore C6): CMake starts the command in a job object that lets grandchildren break away, so when `timeout` or
# a stopped agent killed this wrapper, a ctest or cmake started through `cmd /c start /b` kept running and collided with
# the next run. On Windows the wrapper therefore runs the command through mg_job_run (tools/job_run), which keeps the
# whole tree in a kill-on-close job: killing the wrapper (or any process above it) ends the tree. The runner is taken
# from -DJOB_RUNNER=<exe>, else MG_JOB_RUNNER, else build/windows-msvc-ninja/Release or build/windows-msvc/Release of
# this checkout and then of the main checkout; it runs from a copy <TOKEN_DIR>/job-run-<token>.exe. -DJOB_RUNNER=OFF,
# or no runner built yet, runs the command directly as before (with a status line).
#
# Pools (owner approval 2026-12-07, CLAUDE.md slot rule C: 4 build tokens plus 3 test tokens in place of 5 combined):
# -DPOOL=build (the default) is the pool described above with SLOTS default 4: token-N.lock, gate share GATE_SLOTS
# default 3 from MG_BUILD_TOKEN_GATE_SLOTS. -DPOOL=test is a separate pool for `ctest` runs: test-N.lock, SLOTS default 3, gate share
# default 2 from MG_TEST_TOKEN_GATE_SLOTS, job runner copy job-run-test-N.exe. The pools never block each other, so a
# long test tail no longer keeps builds waiting (measured 2026-12-07: four test runs held the tokens at 28% CPU while
# four builds waited). gate.lock limits both pools; the gate takes neither and never waits.
#
# Quick pool (owner 2026-12-10 ~20:00 EST, lead session, "Yes, add it"): -DPOOL=quick is a third pool for short
# targeted ctest runs (agent feature tests, research's governance/docs checks): quick-N.lock, SLOTS default 2, job
# runner copy job-run-quick-N.exe. gate.lock does not reduce it. The time limit is enforced, not trusted: the command
# is killed after QUICK_LIMIT seconds of wall time (default and maximum 900; a lower value is allowed) and the wrapper
# exits 124 with a message, so long runs cannot hide in this pool. The job runner ends the whole process tree.
#
# Quiet stretch (2026-12-12): while the file <TOKEN_DIR>/QUIET exists, a timing run needs the machine to itself, so no
# new command starts in any pool. Wait mode waits (exit 3 after MAX_WAIT, as usual), try mode returns 2, and the message
# says why and since when. Running commands are not stopped. Whoever runs the quiet stretch:
#   1. creates QUIET (its first line may say who and why; the message shows it),
#   2. waits until the running builds and tests have ended,
#   3. runs the timing, and 4. deletes QUIET. Nothing deletes it automatically.
#
# TOKEN_DIR defaults to the MG_BUILD_TOKEN_DIR environment variable, otherwise to .claude/worktrees/build-tokens
# beside the main checkout (found from the git common directory), so every slot shares the same tokens.
#
# Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard CMake only; no shell, no
# operating-system API calls, no network.

cmake_minimum_required(VERSION 3.29)

# Gate probe (lead fix 2026-12-16): `cmake -D_MG_PROBE_GATE=<TOKEN_DIR>/gate.lock -P build_token.cmake` exits 0 when it
# can take gate.lock (no gate running) and 1 when it cannot. The wrapper runs the probe in this child process, so the
# lock and its file handle end with the child: a probe in the wrapper itself left gate.lock open in the token holder
# for its whole command, and other waiters then saw a phantom gate and capped the pool.
set(_mg_self "${CMAKE_CURRENT_LIST_FILE}")
if(DEFINED _MG_PROBE_GATE)
    file(LOCK "${_MG_PROBE_GATE}" GUARD PROCESS RESULT_VARIABLE _r TIMEOUT 0)
    if(_r STREQUAL "0")
        cmake_language(EXIT 0)
    endif()
    cmake_language(EXIT 1)
endif()

# MG-988 (L2): host rule (cmake/host_platform.cmake). The job runner is a Windows job object, so only a Windows
# host wraps the command in mg_job_run; any other host runs the command directly and says so.
include("${CMAKE_CURRENT_LIST_DIR}/host_platform.cmake" OPTIONAL RESULT_VARIABLE _mg_host_rule)
if(NOT _mg_host_rule)
    # Copied without its sibling host_platform.cmake (test fixtures copy single scripts): the real host's values.
    if(CMAKE_HOST_WIN32)
        set(MG_HOST_WINDOWS ON)
    else()
        set(MG_HOST_WINDOWS OFF)
    endif()
endif()

set(_args "")
set(_seen FALSE)
math(EXPR _last "${CMAKE_ARGC} - 1")
foreach(i RANGE 0 ${_last})
    if(_seen)
        list(APPEND _args "${CMAKE_ARGV${i}}")
    elseif("${CMAKE_ARGV${i}}" STREQUAL "--")
        set(_seen TRUE)
    endif()
endforeach()
if(NOT _args)
    message(FATAL_ERROR "build_token: no command given (usage: cmake -P cmake/build_token.cmake -- <command> [args...])")
endif()

# Refuse `start [switches] <file>.cmd|.bat` (the token leak above); `start ... cmd /c <file>.cmd` is fine.
foreach(_a IN LISTS _args)
    string(TOLOWER " ${_a}" _l)
    if(_l MATCHES "[ \t&|(]start([ \t]+\"[^\"]*\")?([ \t]+/[a-z]+)*[ \t]+(\"[^\"]+\\.(cmd|bat)\"|[^ \t\"&|]+\\.(cmd|bat))([ \t&|)]|$)")
        message(STATUS "build_token: refused: '${_a}' starts a batch file with `start` and no `cmd /c`; that "
                       "interpreter does not end, so the token would never be released. Use "
                       "`start /belownormal /wait /b cmd /c <file>.cmd` (see the header of cmake/build_token.cmake).")
        cmake_language(EXIT 4)
    endif()
endforeach()

if(NOT DEFINED POOL OR POOL STREQUAL "")
    set(POOL build)
endif()
if(POOL STREQUAL "build")
    set(_file_prefix "token")
    set(_runner_prefix "job-run")
    set(_noun "token")
    set(_default_slots 4)
    set(_gate_env MG_BUILD_TOKEN_GATE_SLOTS)
    set(_default_gate_slots 3)
elseif(POOL STREQUAL "test")
    set(_file_prefix "test")
    set(_runner_prefix "job-run-test")
    set(_noun "test token")
    set(_default_slots 3)
    set(_gate_env MG_TEST_TOKEN_GATE_SLOTS)
    set(_default_gate_slots 2)
elseif(POOL STREQUAL "quick")
    set(_file_prefix "quick")
    set(_runner_prefix "job-run-quick")
    set(_noun "quick token")
    set(_default_slots 2)
    set(_gate_env "")
    set(_default_gate_slots 0)  # 0: gate.lock does not reduce this pool
else()
    message(FATAL_ERROR "build_token: POOL must be build, test or quick, got '${POOL}'")
endif()
set(_limit_args "")
if(POOL STREQUAL "quick")
    if(NOT DEFINED QUICK_LIMIT OR QUICK_LIMIT STREQUAL "")
        set(QUICK_LIMIT 900)
    endif()
    if(NOT QUICK_LIMIT MATCHES "^[1-9][0-9]*$" OR QUICK_LIMIT GREATER 900)
        message(FATAL_ERROR "build_token: QUICK_LIMIT must be a whole number of seconds from 1 to 900, got '${QUICK_LIMIT}'")
    endif()
    set(_limit_args TIMEOUT ${QUICK_LIMIT})
endif()
if(NOT DEFINED SLOTS OR SLOTS STREQUAL "")
    set(SLOTS ${_default_slots})
endif()
if(NOT SLOTS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "build_token: SLOTS must be a positive integer, got '${SLOTS}'")
endif()
if(POOL STREQUAL "quick")
    set(GATE_SLOTS ${SLOTS})  # not reduced under gate.lock (owner 2026-12-10)
elseif(NOT DEFINED GATE_SLOTS OR GATE_SLOTS STREQUAL "")
    set(GATE_SLOTS "$ENV{${_gate_env}}")
endif()
if(GATE_SLOTS STREQUAL "")
    set(GATE_SLOTS ${_default_gate_slots})
endif()
if(NOT GATE_SLOTS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "build_token: GATE_SLOTS must be a positive integer, got '${GATE_SLOTS}'")
endif()
if(NOT DEFINED MODE OR MODE STREQUAL "")
    set(MODE wait)
endif()
if(NOT MODE MATCHES "^(wait|try)$")
    message(FATAL_ERROR "build_token: MODE must be wait or try, got '${MODE}'")
endif()
if(NOT DEFINED MAX_WAIT OR MAX_WAIT STREQUAL "")
    set(MAX_WAIT 1800)
endif()

if(NOT DEFINED TOKEN_DIR OR TOKEN_DIR STREQUAL "")
    set(TOKEN_DIR "$ENV{MG_BUILD_TOKEN_DIR}")
endif()
if(TOKEN_DIR STREQUAL "")
    get_filename_component(_here "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
    execute_process(COMMAND git -C "${_here}" rev-parse --path-format=absolute --git-common-dir
                    OUTPUT_VARIABLE _common OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _rc ERROR_QUIET)
    if(NOT _rc EQUAL 0 OR _common STREQUAL "")
        message(FATAL_ERROR "build_token: cannot find the git common directory from ${_here}; set TOKEN_DIR")
    endif()
    get_filename_component(_main "${_common}/.." ABSOLUTE)
    set(TOKEN_DIR "${_main}/.claude/worktrees/build-tokens")
endif()
file(MAKE_DIRECTORY "${TOKEN_DIR}")

# Why nothing may start now: a sentence about the QUIET file, or empty when there is none.
function(_quiet_reason out)
    set(${out} "" PARENT_SCOPE)
    set(file "${TOKEN_DIR}/QUIET")
    file(TIMESTAMP "${file}" since "%Y-%m-%d %H:%M")
    file(TIMESTAMP "${file}" since_seconds "%s" UTC)
    if(since STREQUAL "" OR since_seconds STREQUAL "")
        return()  # no such file, or it was deleted between the two reads: the quiet stretch is over
    endif()
    set(reason "quiet stretch since ${since}: no new builds or tests start while ${file} exists")
    # A separate command reads the note, because the file may be deleted at any moment and file(READ) would then fail.
    execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${file}" OUTPUT_VARIABLE note ERROR_QUIET)
    string(REGEX REPLACE "[\r\n].*" "" note "${note}")
    if(NOT note STREQUAL "")
        string(APPEND reason " (${note})")
    endif()
    string(TIMESTAMP now "%s" UTC)
    math(EXPR age "${now} - ${since_seconds}")
    if(age GREATER 14400)
        string(APPEND reason ". It is older than 4 hours: ask whoever runs the quiet stretch if it is still needed")
    endif()
    set(${out} "${reason}" PARENT_SCOPE)
endfunction()

set(_token "")
set(_waited 0)
while(TRUE)
    _quiet_reason(_quiet)
    # Chore C12: a running gate holds gate.lock; then agents scan only tokens 1..GATE_SLOTS. The probe runs in a child
    # process (top of this file), so no handle stays open here. A gate holds the lock for its whole run, another
    # waiter's probe only for an instant, so a busy lock counts as a gate only when a second probe 1 s later agrees.
    # Holders of a higher token keep it until their command ends (no preemption).
    set(_limit ${SLOTS})
    if(GATE_SLOTS LESS SLOTS)
        foreach(_attempt 1 2)
            execute_process(COMMAND "${CMAKE_COMMAND}" "-D_MG_PROBE_GATE=${TOKEN_DIR}/gate.lock" -P "${_mg_self}"
                            RESULT_VARIABLE _g OUTPUT_QUIET ERROR_QUIET)
            if(_g STREQUAL "0")
                break()
            elseif(_attempt EQUAL 1)
                execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
            else()
                set(_limit ${GATE_SLOTS})
            endif()
        endforeach()
    endif()
    if(_quiet STREQUAL "")
        foreach(i RANGE 1 ${_limit})
            file(LOCK "${TOKEN_DIR}/${_file_prefix}-${i}.lock" GUARD PROCESS RESULT_VARIABLE _r TIMEOUT 0)
            if(_r STREQUAL "0")
                set(_token ${i})
                break()
            endif()
        endforeach()
        # Look again with the token in hand: whoever created QUIET in between may already have seen every token free.
        _quiet_reason(_quiet)
        if(NOT _token STREQUAL "" AND NOT _quiet STREQUAL "")
            file(LOCK "${TOKEN_DIR}/${_file_prefix}-${_token}.lock" RELEASE)
            set(_token "")
        endif()
    endif()
    if(NOT _token STREQUAL "")
        break()
    endif()
    if(NOT _quiet STREQUAL "")
        set(_busy "${_quiet}")
    elseif(_limit LESS SLOTS)
        set(_busy "gate running: agents limited to ${_limit} ${_noun}s; all ${_limit} are taken")
        # gate.owner (cmake/gate.cmake) names the holder of gate.lock, so a refusal says which gate it is.
        if(EXISTS "${TOKEN_DIR}/gate.owner")
            file(STRINGS "${TOKEN_DIR}/gate.owner" _owner LIMIT_COUNT 1)
            set(_busy "${_busy} (gate: ${_owner})")
        endif()
    else()
        set(_busy "all ${SLOTS} ${_noun}s are taken")
    endif()
    if(MODE STREQUAL "try")
        message(STATUS "build_token: ${_busy} (try mode)")
        cmake_language(EXIT 2)
    endif()
    if(_waited GREATER_EQUAL MAX_WAIT)
        message(STATUS "build_token: no ${_noun} came free in ${MAX_WAIT} s; last reason: ${_busy}")
        cmake_language(EXIT 3)
    endif()
    math(EXPR _report "${_waited} % 300")
    if(_report EQUAL 0)
        message(STATUS "build_token: ${_busy}; waiting (${_waited} s so far)")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 15)
    math(EXPR _waited "${_waited} + 15")
endwhile()

message(STATUS "build_token: ${_noun} ${_token}/${SLOTS} taken")

# Chore C6: run the command under mg_job_run (see the header) from a per-token copy, so a build that relinks the
# runner never finds it in use. No runner found or the copy failed: the command runs directly, as before.
set(_run ${_args})
if(NOT MG_HOST_WINDOWS)
    message(STATUS "build_token: no job runner on this host (Windows job objects only); the command runs directly")
elseif(NOT JOB_RUNNER STREQUAL "OFF")
    set(_runner "${JOB_RUNNER}")
    if(_runner STREQUAL "")
        set(_runner "$ENV{MG_JOB_RUNNER}")
    endif()
    if(_runner STREQUAL "")
        get_filename_component(_src "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
        set(_roots "${_src}")
        execute_process(COMMAND git -C "${_src}" rev-parse --path-format=absolute --git-common-dir
                        OUTPUT_VARIABLE _common OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _grc ERROR_QUIET)
        if(_grc EQUAL 0 AND NOT _common STREQUAL "")
            get_filename_component(_mainroot "${_common}/.." ABSOLUTE)
            list(APPEND _roots "${_mainroot}")
        endif()
        foreach(_root IN LISTS _roots)
            if(_runner STREQUAL "")
                # The newest of the checkout's two builds: on 2026-12-12 the main checkout's Ninja copy was six days
                # old and lacked the compiler cache server start and the private desktop (chores C23, C26).
                foreach(_tree windows-msvc-ninja/Release windows-msvc/Release)
                    set(_built "${_root}/build/${_tree}/mg_job_run.exe")
                    if(EXISTS "${_built}" AND (_runner STREQUAL "" OR "${_built}" IS_NEWER_THAN "${_runner}"))
                        set(_runner "${_built}")
                    endif()
                endforeach()
            endif()
        endforeach()
    endif()
    if(NOT _runner STREQUAL "" AND EXISTS "${_runner}")
        set(_copy "${TOKEN_DIR}/${_runner_prefix}-${_token}.exe")
        file(COPY_FILE "${_runner}" "${_copy}" ONLY_IF_DIFFERENT RESULT _crc)
        if(_crc STREQUAL "0")
            set(_run "${_copy}" ${_args})
        else()
            message(STATUS "build_token: could not copy the job runner (${_crc}); running without it")
        endif()
    else()
        # Chore C17 (2026-12-06): fail closed. Without the runner, children inherit the default error mode and a
        # loader-init failure (0xC0000142 under load) shows a modal dialog on the desktop for every start. Build
        # mg_job_run, set JOB_RUNNER / MG_JOB_RUNNER, or pass -DJOB_RUNNER=OFF to run unwrapped on purpose.
        message(FATAL_ERROR "build_token: no mg_job_run found; refusing to run without it (see chore C17). "
                            "Build target mg_job_run, set JOB_RUNNER or MG_JOB_RUNNER, or pass -DJOB_RUNNER=OFF.")
    endif()
endif()

# Shared compiler cache (cmake/MidiGenesisSharedCache.cmake): its server must run outside every job, or stopping one
# build would end it for all. mg_job_run already starts a missing sccache server outside its job, for the cache folder
# and port in its environment. So it runs once here with the second server's settings and a command that does nothing.
# Only for the build pool, and only when a build tree of this checkout switched the sharing on.
cmake_path(GET TOKEN_DIR PARENT_PATH _shared_main)   # <main>/.claude/worktrees
cmake_path(GET _shared_main PARENT_PATH _shared_main)
cmake_path(GET _shared_main PARENT_PATH _shared_main)
set(_sharing "")
if("${_crc}" STREQUAL "0" AND POOL STREQUAL "build" AND EXISTS "${_shared_main}/.sccache-shared")
    file(GLOB _caches "${CMAKE_CURRENT_LIST_DIR}/../build/*/CMakeCache.txt")
    foreach(_cache IN LISTS _caches)
        file(STRINGS "${_cache}" _on REGEX "^MIDIGENESIS_SCCACHE_SHARED:" LIMIT_COUNT 1)
        string(REGEX REPLACE "^[^=]*=" "" _on "${_on}")
        if(_on)  # every spelling CMake accepts: ON, yes, Y, true, 1
            cmake_path(NORMAL_PATH _cache)
            list(APPEND _sharing "${_cache}")
        endif()
    endforeach()
endif()
if(NOT _sharing STREQUAL "")
    include("${CMAKE_CURRENT_LIST_DIR}/shared_cache_settings.cmake")
    mg_shared_cache_environment("${_shared_main}" _shared_environment)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=SCCACHE_BASEDIRS --unset=SCCACHE_CONF
                            ${_shared_environment} "${_copy}" "${CMAKE_COMMAND}" -E true
                    TIMEOUT 60)
    # The job runner does not report a failed start, so ask the server itself. Only the port is given here: without a
    # server, sccache would otherwise print the settings from this environment as if they were a server's. The limit is
    # for a program on that port that never answers; without it the wrapper would keep its token forever.
    list(FILTER _shared_environment INCLUDE REGEX "^SCCACHE_SERVER_PORT=")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env --unset=SCCACHE_DIR --unset=SCCACHE_DIRECT --unset=SCCACHE_CONF
                            ${_shared_environment} sccache --show-stats
                    TIMEOUT 30 RESULT_VARIABLE _stats_rc OUTPUT_VARIABLE _stats ERROR_VARIABLE _stats_error)
    string(REPLACE "\\\\" "/" _stats "${_stats}")
    string(FIND "${_stats}" "${_shared_main}/.sccache-shared" _right_folder)
    if(_right_folder EQUAL -1 OR NOT _stats MATCHES "preprocessor mode\\?  *no")
        message(STATUS "build_token: ${_noun} ${_token}/${SLOTS} released (exit 1)")
        message(FATAL_ERROR "build_token: the shared compiler cache server is not running with the right settings "
                            "(${_shared_environment}, answer: ${_stats_rc}). Nothing was built. The sharing is on in: "
                            "${_sharing}. To build without it, configure that tree with "
                            "-DMIDIGENESIS_SCCACHE_SHARED=OFF.\n${_stats}${_stats_error}")
    endif()
endif()

execute_process(COMMAND ${_run} RESULT_VARIABLE _rc ${_limit_args})
if(POOL STREQUAL "quick" AND NOT _rc MATCHES "^[0-9]+$" AND _rc MATCHES "timeout")
    message(STATUS "build_token: quick pool limit: the command ran longer than ${QUICK_LIMIT} s and was stopped; "
                   "run long tests through -DPOOL=test instead")
    message(STATUS "build_token: ${_noun} ${_token}/${SLOTS} released (exit 124)")
    cmake_language(EXIT 124)
endif()
message(STATUS "build_token: ${_noun} ${_token}/${SLOTS} released (exit ${_rc})")
if(NOT _rc MATCHES "^[0-9]+$")
    message(STATUS "build_token: command did not run: ${_rc}")
    cmake_language(EXIT 1)
endif()
cmake_language(EXIT ${_rc})
