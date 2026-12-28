# Machine-wide build token (owner 2026-12-05, throughput approval C).
#
# Up to 7 agents may run at once, but at most SLOTS (default 6) of them may run a `cmake --build` at the same time, and
# at most 3 a `ctest` run (POOL=test, below), plus 2 short runs in the quick pool (POOL=quick, below). An agent runs those commands through this wrapper:
#
#   cmake [-DPOOL=build|test|quick] [-DQUICK_LIMIT=900] [-DSLOTS=6] [-DGATE_SLOTS=3] [-DMODE=wait|try] [-DMAX_WAIT=1800] [-DTOKEN_DIR=<dir>] -P cmake/build_token.cmake -- <command> [args...]
#
# The wrapper takes one of SLOTS token files with file(LOCK ... GUARD PROCESS), runs the command with its output
# passed through, and exits with the command's exit code. The operating system releases the lock when this process
# ends, so a killed or crashed agent never leaves a stale token behind.
#
# MODE=wait (default) retries every 15 s for at most MAX_WAIT seconds and exits 3 if no token came free.
# MODE=try returns 2 at once when every token is taken, so the agent can do Spec Kit work and try again later.
# Wait record (B15.5, the evening machine numbers): a wait-mode caller that had to wait appends one tab-separated line
# to <TOKEN_DIR>/waits.log when it gets a token or gives up: end time (UTC), pool, seconds waited, taken or timeout,
# folder, last reason. A caller that got a token at once writes nothing; try mode writes nothing.
#
# Waiting line (MG-4906): the caller that has waited longest gets the next token. A caller that finds no token leaves a
# ticket, an empty file in <TOKEN_DIR>/queue/ whose name says everything, so nobody has to read another caller's file:
#   <pool>-<SLOTS>-<GATE_SLOTS>_<start>_<last sign of life>_<w|l>_<folder key>_<id>.ticket   (w: waiting, l: has left)
# A waiting caller renames its ticket at every look (15 s). While an earlier ticket of the same pool and limits is
# waiting, a caller takes no shared token; try mode then returns 2. The rules that keep the line from blocking anyone:
#   - a waiting ticket without a sign of life for 120 s (a killed caller) no longer counts;
#   - a waiting caller holds a lock on <TOKEN_DIR>/queue/<id>.lock, which the system frees when the caller ends in any way.
#     So a new call from the folder of a killed caller sees at once that it is gone, and takes its place without the 120 s.
#     A ticket without a lock file (an older copy of this file) keeps the 120 s;
#   - a caller that gives up (exit 2 or 3) marks its ticket as left. It no longer counts, but the next call from the same
#     folder within 10 minutes gets the old place back (also after a kill). Tickets older than that are deleted;
#   - the reserved critical-path token does not go through the line;
#   - a file whose name is no ticket name is skipped, and the caller names it once in its output; the line goes on;
#   - a ticket that cannot be renamed (another program has it open; CMake itself tries for about 2 s) keeps its place, and
#     the next look tries again;
#   - no ticket can be written: this caller goes on without the line, as before MG-4906, and writes one `no-queue` line
#     with the reason to waits.log. MAX_WAIT holds in every case;
#   - a checkout with an older copy of this file has no tickets. It cannot hold up this one, but it can still take a token
#     out of turn until it has this copy too.
# Gates do not take a token: they keep priority (owner 2026-12-03/05).
# Gate share (chore C12): a running gate holds <TOKEN_DIR>/gate.lock (cmake/gate.cmake). While it does, agents may take
# only tokens 1..GATE_SLOTS (-DGATE_SLOTS, else MG_BUILD_TOKEN_GATE_SLOTS, default 4 in the build pool,
# the total number of builds a gate allows; one fewer for the others when a critical-path folder is named, below); the wait and try messages say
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
# -DPOOL=build (the default) is the pool described above with SLOTS default 6 (owner 2026-12-20, "6 tokens at -j 5
# (Recommended)"; agent builds use -j 5): token-N.lock, gate share GATE_SLOTS default 4 from MG_BUILD_TOKEN_GATE_SLOTS.
# -DPOOL=test is a separate pool for `ctest` runs: test-N.lock, SLOTS default 3, gate share default 2
# from MG_TEST_TOKEN_GATE_SLOTS, job runner copy job-run-test-N.exe. The pools never block each other, so a long test tail
# no longer keeps builds waiting (measured 2026-12-07: four test runs held the tokens at 28% CPU while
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
# Reserved critical-path token (CLAUDE.md slot rules, owner 2026-12-18): when <TOKEN_DIR>/critical.owner exists and its
# first line is an absolute path to a folder that exists, the highest build token (token-SLOTS.lock, token 6 by default)
# is kept for commands started in that folder or below it. Every other caller uses tokens 1..SLOTS-1. The lead writes the
# file when naming the critical-path agent and deletes it afterwards. No file, an empty first line or a folder that does
# not exist: nothing is reserved. Paths are compared whole folder by folder (C:/x/perf-gs2 is not inside C:/x/perf-gs),
# ignoring case on Windows. A gate always allows GATE_SLOTS builds in total (4 by default; owner 2026-12-20: "builds get
# 4 of the 6"). With the defaults (6 tokens, gate share 4):
#   no gate, no critical folder: everyone shares tokens 1-6;
#   no gate, critical folder named: others share tokens 1-5, the critical caller also has token 6;
#   gate, no critical folder: everyone shares tokens 1-4 (4 builds);
#   gate, critical folder named: others share tokens 1-3 and the critical caller may still take token 6 (3 + 1 = 4).
# Holders of higher tokens from before the gate keep them until their command ends (no preemption). The test and quick
# pools have no reserved token.
# A token number never used before works on first use: file(LOCK) creates token-N.lock, and the job runner copy
# job-run-N.exe is made from the locally built mg_job_run the same way as for every other token (nothing is downloaded).
#
# Full builds refused (build pool only): a command whose program is cmake (or cmake.exe, any folder) with a `--build`
# argument and no `--target` or `-t` argument is refused with exit 5, before a token is taken, unless it is started in an
# integration folder (the integ-* entries of MG_SHARED_CACHE_FOLDERS, cmake/shared_cache_settings.cmake) or in a perf-*
# folder, both directly under the folder that holds TOKEN_DIR (<main>/.claude/worktrees). Agents build only the targets
# they need. Gates do not go through this wrapper (cmake/gate.cmake only holds gate.lock), so they are not affected.
# Only the wrapped command itself is checked: a build started from inside `cmd /c` or a script is not looked into.
#
# Exit codes of the wrapper itself: 1 usage error or the command did not run, 2 busy in try mode, 3 no token within
# MAX_WAIT, 4 a bare batch file started with `start`, 5 a full build refused, 124 quick-pool time limit. Any other code is
# the command's own.
#
# Record (MG-4425): while a token is held, <TOKEN_DIR>/<token>.owner (token-3.owner, test-1.owner, ...) holds two lines, the
# folder the command was started in and the command. cmake/agent_slot.cmake (ACTION=builds) reads it, so that it never
# removes a build tree in use. A wrapper that is killed leaves its record behind; it counts only while the lock is held.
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

# _args is only for looking at the command. As a list it splits an argument that contains a semicolon and drops an empty
# one, so the command itself runs from _quoted: one quoted "${CMAKE_ARGVn}" per argument, which arrives unchanged.
set(_args "")
set(_quoted "")
set(_seen FALSE)
math(EXPR _last "${CMAKE_ARGC} - 1")
foreach(i RANGE 0 ${_last})
    if(_seen)
        list(APPEND _args "${CMAKE_ARGV${i}}")
        string(APPEND _quoted " \"\${CMAKE_ARGV${i}}\"")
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
    set(_default_slots 6)
    set(_gate_env MG_BUILD_TOKEN_GATE_SLOTS)
    set(_default_gate_slots 4)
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

# In script mode CMake sets CMAKE_CURRENT_BINARY_DIR to the folder the wrapper was started in.
set(_cwd "${CMAKE_CURRENT_BINARY_DIR}")
# <main>/.claude/worktrees: the folder that holds TOKEN_DIR, and the home of the integ-* and perf-* folders.
get_filename_component(_worktrees "${TOKEN_DIR}" ABSOLUTE)
get_filename_component(_worktrees "${_worktrees}" DIRECTORY)

# Sets OUT to TRUE when folder PATH is folder ROOT or lies inside it. Both are made absolute with links resolved (the
# current folder comes back resolved on macOS, for example) and tidied (forward slashes, no "." or "..", no slash at
# the end); on Windows case is ignored. A slash is added to both before comparing, so the match stops at a folder
# boundary: C:/x/perf-gs2 is not inside C:/x/perf-gs.
function(_mg_inside path root out)
    foreach(_v path root)
        file(REAL_PATH "${${_v}}" _p)
        file(TO_CMAKE_PATH "${_p}" _p)
        cmake_path(NORMAL_PATH _p)
        string(REGEX REPLACE "/+$" "" _p "${_p}")  # drop slashes at the end
        if(CMAKE_HOST_WIN32)
            string(TOLOWER "${_p}" _p)
        endif()
        set(_n_${_v} "${_p}/")
    endforeach()
    string(FIND "${_n_path}" "${_n_root}" _pos)
    if(_pos EQUAL 0)
        set(${out} TRUE PARENT_SCOPE)
    else()
        set(${out} FALSE PARENT_SCOPE)
    endif()
endfunction()

# The critical-path folder named by <TOKEN_DIR>/critical.owner, or empty when nothing is reserved (no file, empty first
# line, not an absolute path, or no such folder). Read through a separate command, like QUIET, because the lead may
# delete the file at any moment.
function(_critical_owner out)
    set(${out} "" PARENT_SCOPE)
    if(NOT EXISTS "${TOKEN_DIR}/critical.owner")
        return()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${TOKEN_DIR}/critical.owner"
                    OUTPUT_VARIABLE line ERROR_QUIET RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        return()
    endif()
    string(REGEX REPLACE "[\r\n].*" "" line "${line}")  # first line only
    string(STRIP "${line}" line)
    if(line STREQUAL "" OR NOT IS_ABSOLUTE "${line}" OR NOT IS_DIRECTORY "${line}")
        return()
    endif()
    set(${out} "${line}" PARENT_SCOPE)
endfunction()

# Full builds refused (see the header): exit 5 before any token is taken.
if(POOL STREQUAL "build")
    list(GET _args 0 _program)
    get_filename_component(_program "${_program}" NAME)
    string(TOLOWER "${_program}" _program)
    if((_program STREQUAL "cmake" OR _program STREQUAL "cmake.exe") AND "--build" IN_LIST _args
       AND NOT "--target" IN_LIST _args AND NOT "-t" IN_LIST _args)
        set(_allowed FALSE)
        set(MG_SHARED_CACHE_FOLDERS "")
        include("${CMAKE_CURRENT_LIST_DIR}/shared_cache_settings.cmake" OPTIONAL)
        foreach(_folder IN LISTS MG_SHARED_CACHE_FOLDERS)
            string(FIND "${_folder}" "integ-" _pos)
            # A listed integration folder that does not exist yet cannot hold the caller (and file(REAL_PATH) would warn).
            if(_pos EQUAL 0 AND IS_DIRECTORY "${_worktrees}/${_folder}")
                _mg_inside("${_cwd}" "${_worktrees}/${_folder}" _in)
                if(_in)
                    set(_allowed TRUE)
                endif()
            endif()
        endforeach()
        file(GLOB _perf_folders LIST_DIRECTORIES true "${_worktrees}/perf-*")
        foreach(_folder IN LISTS _perf_folders)
            if(IS_DIRECTORY "${_folder}")
                _mg_inside("${_cwd}" "${_folder}" _in)
                if(_in)
                    set(_allowed TRUE)
                endif()
            endif()
        endforeach()
        if(NOT _allowed)
            message(STATUS "build_token: refused (exit 5): a full `cmake --build` with no --target, started in ${_cwd}. "
                           "Build only the targets you need (--target <name> ...). Full builds run only in an "
                           "integration folder (integ-*, cmake/shared_cache_settings.cmake) or a perf-* folder in "
                           "${_worktrees}.")
            cmake_language(EXIT 5)
        endif()
    endif()
endif()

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

# One line in waits.log per caller that waited (header). Seconds come from the clock, so probe time counts too. The
# lock keeps two callers' lines apart; a record that cannot be written never stops the caller.
function(_log_wait outcome reason)
    string(TIMESTAMP _now "%s" UTC)
    math(EXPR _secs "${_now} - ${_wait_start}")
    if(_secs LESS_EQUAL 0 AND NOT outcome STREQUAL "no-queue")
        return()
    endif()
    string(TIMESTAMP _stamp "%Y-%m-%dT%H:%M:%SZ" UTC)
    string(REGEX REPLACE "[\t\r\n]" " " reason "${reason}")
    file(LOCK "${TOKEN_DIR}/waits.log.lock" GUARD FUNCTION RESULT_VARIABLE _lr TIMEOUT 5)
    if(NOT _lr STREQUAL "0")
        return()
    endif()
    file(APPEND "${TOKEN_DIR}/waits.log" "${_stamp}\t${POOL}\t${_secs}\t${outcome}\t${_cwd}\t${reason}\n")
endfunction()

string(TIMESTAMP _wait_start "%s" UTC)
# The waiting line (header). _ticket is this caller's ticket file, empty while it has none.
set(_queue "${TOKEN_DIR}/queue")
set(_queue_on TRUE)
set(_line "${POOL}-${SLOTS}-${GATE_SLOTS}")
set(_ticket "")
set(_queue_skipped "")
string(TIMESTAMP _ticket_start "%s%f" UTC)  # 16 digits, so that text order is time order
string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef _ticket_id)
set(_ticket_key "${_cwd}")
if(CMAKE_HOST_WIN32)
    string(TOLOWER "${_ticket_key}" _ticket_key)
endif()
string(MD5 _ticket_key "${_ticket_key}")
set(_ticket_pattern "^([a-z]+-[0-9]+-[0-9]+)_([0-9]+)_([0-9]+)_([wl])_([0-9a-f]+)_([0-9a-f]+)[.]ticket$")

# Child commands, because file(MAKE_DIRECTORY) and file(TOUCH) would end this script when they fail.
function(_queue_touch file)
    if(NOT IS_DIRECTORY "${_queue}")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E make_directory "${_queue}" OUTPUT_QUIET ERROR_QUIET)
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E touch "${file}" OUTPUT_QUIET ERROR_QUIET)
endfunction()

# Holds this caller's lock file until the caller ends (header). Called before its first waiting ticket appears, so nobody
# ever sees that ticket with a free lock. Without a lock file only the 120 s rule holds.
function(_ticket_hold)
    set(lock "${_queue}/${_ticket_id}.lock")
    _queue_touch("${lock}")
    if(EXISTS "${lock}")
        file(LOCK "${lock}" GUARD PROCESS RESULT_VARIABLE result TIMEOUT 0)
        if(NOT result STREQUAL "0")
            file(REMOVE "${lock}")
        endif()
    endif()
endfunction()

# Frees the lock file. It stays when the ticket could not be marked as left, so that this folder's next call sees at once
# that nobody waits behind that ticket.
function(_ticket_free)
    set(lock "${_queue}/${_ticket_id}.lock")
    if(EXISTS "${lock}")
        file(LOCK "${lock}" RELEASE)
        if(NOT EXISTS "${_ticket}" OR NOT _ticket MATCHES "_w_[0-9a-f]+_[0-9a-f]+[.]ticket$")
            file(REMOVE "${lock}")
        endif()
    endif()
endfunction()

# Writes this caller's ticket, or renews its sign of life. STATE: w (waiting) or l (has left). ERROR names the variable
# that gets the reason when no ticket can be written; the loop below then goes on without the line.
function(_ticket_write state error)
    string(TIMESTAMP now "%s" UTC)
    set(new "${_queue}/${_line}_${_ticket_start}_${now}_${state}_${_ticket_key}_${_ticket_id}.ticket")
    if(new STREQUAL _ticket)
        return()
    endif()
    if(NOT _ticket STREQUAL "")
        file(RENAME "${_ticket}" "${new}" RESULT result)
        if(result STREQUAL "0")
            set(_ticket "${new}" PARENT_SCOPE)
            return()
        elseif(EXISTS "${_ticket}")
            return()  # another program has the file open: the place stays, the next look tries again
        endif()
    endif()
    _queue_touch("${new}")
    if(EXISTS "${new}")
        set(_ticket "${new}" PARENT_SCOPE)
    else()
        set(${error} "no ticket can be written in ${_queue}" PARENT_SCOPE)
    endif()
endfunction()

# AHEAD: how many earlier callers are waiting. MINE_BEFORE: the oldest ticket that an earlier call from this folder left,
# by giving up or by being killed. Only the first look (FIRST is TRUE) asks whether a waiting caller of this folder is gone.
function(_queue_look first ahead mine_before)
    set(count 0)
    set(before "")
    string(TIMESTAMP now "%s" UTC)
    file(GLOB names RELATIVE "${_queue}" "${_queue}/*.ticket")
    list(SORT names)
    foreach(name IN LISTS names)
        if(NOT name MATCHES "${_ticket_pattern}")
            if(NOT name IN_LIST _queue_skipped)
                message(STATUS "build_token: not a ticket name, skipped: ${_queue}/${name}")
                list(APPEND _queue_skipped "${name}")
                set(_queue_skipped "${_queue_skipped}" PARENT_SCOPE)
            endif()
            continue()
        endif()
        set(line "${CMAKE_MATCH_1}")
        set(place "${CMAKE_MATCH_2}_${CMAKE_MATCH_6}")
        set(state "${CMAKE_MATCH_4}")
        set(key "${CMAKE_MATCH_5}")
        set(id "${CMAKE_MATCH_6}")
        math(EXPR age "${now} - ${CMAKE_MATCH_3}")
        if(age LESS 0)
            math(EXPR age "0 - ${age}")  # the clock was set back
        endif()
        if(first AND state STREQUAL "w" AND key STREQUAL _ticket_key AND line STREQUAL _line
           AND EXISTS "${_queue}/${id}.lock")
            # In a child process (top of this file), so no handle on that lock stays open here.
            execute_process(COMMAND "${CMAKE_COMMAND}" "-D_MG_PROBE_GATE=${_queue}/${id}.lock" -P "${_mg_self}"
                            RESULT_VARIABLE gone OUTPUT_QUIET ERROR_QUIET)
            if(gone STREQUAL "0")
                set(state l)
            endif()
        endif()
        if(id STREQUAL _ticket_id)
            continue()
        elseif(age GREATER 600)
            file(REMOVE "${_queue}/${name}" "${_queue}/${id}.lock")
        elseif(NOT line STREQUAL _line)
            continue()
        elseif(state STREQUAL "w" AND age LESS_EQUAL 120)
            if(_ticket STREQUAL "" OR place STRLESS "${_ticket_start}_${_ticket_id}")
                math(EXPR count "${count} + 1")
            endif()
        elseif(key STREQUAL _ticket_key AND before STREQUAL "")
            set(before "${name}")
        endif()
    endforeach()
    set(${ahead} ${count} PARENT_SCOPE)
    set(${mine_before} "${before}" PARENT_SCOPE)
endfunction()

# Something is wrong with the line: say so once and go on without it.
macro(_queue_leave)
    message(STATUS "build_token: going on without the waiting line: ${_queue_error}")
    _log_wait(no-queue "${_queue_error}")
    if(NOT _ticket STREQUAL "")
        file(REMOVE "${_ticket}")
    endif()
    _ticket_free()
    set(_ticket "")
    set(_queue_on FALSE)
    set(_queue_error "")
    set(_ahead 0)
endmacro()

set(_queue_error "")
_queue_look(TRUE _ahead _before)
if(NOT _before STREQUAL "" AND _before MATCHES "${_ticket_pattern}")
    # Take the old place back. Of two callers from one folder only one can rename the file; the other starts anew.
    set(_own_start "${_ticket_start}")
    set(_ticket "${_queue}/${_before}")
    set(_ticket_start "${CMAKE_MATCH_2}")
    set(_before_lock "${_queue}/${CMAKE_MATCH_6}.lock")
    _ticket_hold()
    string(TIMESTAMP _now "%s" UTC)
    set(_new "${_queue}/${_line}_${_ticket_start}_${_now}_w_${_ticket_key}_${_ticket_id}.ticket")
    file(RENAME "${_ticket}" "${_new}" RESULT _renamed)
    if(_renamed STREQUAL "0")
        set(_ticket "${_new}")
        file(REMOVE "${_before_lock}")
    else()
        set(_ticket "")
        _ticket_free()
        set(_ticket_start "${_own_start}")
    endif()
endif()

set(_token "")
set(_waited 0)
set(_busy "")
while(TRUE)
    _quiet_reason(_quiet)
    # The waiting line: renew this caller's sign of life, then count who is before it.
    set(_ahead 0)
    if(_queue_on)
        if(NOT _ticket STREQUAL "")
            _ticket_write(w _queue_error)
        endif()
        _queue_look(FALSE _ahead _before)
    endif()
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
    # Reserved critical-path token (header): other callers stop at SLOTS-1; the critical caller tries the reserved
    # token first and then the shared ones. During a gate the shared tokens shrink by one (4 -> 1-3 by default), so
    # with the reserved token the gate still allows GATE_SLOTS builds in total. Read again each round, so a change by the lead
    # takes effect while a caller waits.
    set(_open ${_limit})
    set(_scan "")
    set(_critical "")
    set(_mine FALSE)
    if(POOL STREQUAL "build" AND SLOTS GREATER 1)
        _critical_owner(_critical)
    endif()
    if(NOT _critical STREQUAL "")
        _mg_inside("${_cwd}" "${_critical}" _mine)
        if(_limit LESS SLOTS AND _open GREATER 1)
            math(EXPR _open "${_open} - 1")  # gate running: one of its builds is the reserved token
        endif()
        if(_open GREATER_EQUAL SLOTS)
            math(EXPR _open "${SLOTS} - 1")
        endif()
        if(_mine)
            list(APPEND _scan ${SLOTS})
        endif()
    endif()
    if(NOT _queue_error STREQUAL "")
        _queue_leave()
    endif()
    if(_ahead EQUAL 0)
        foreach(i RANGE 1 ${_open})
            list(APPEND _scan ${i})
        endforeach()
    endif()
    if(_quiet STREQUAL "")
        foreach(i IN LISTS _scan)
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
    elseif(_ahead GREATER 0)
        set(_busy "earlier callers are waiting for a ${_noun} (${_ahead} in line before this one)")
    elseif(_limit LESS SLOTS)
        set(_busy "gate running: agents limited to ${_open} ${_noun}s; all ${_open} are taken")
        # gate.owner (cmake/gate.cmake) names the holder of gate.lock, so a refusal says which gate it is.
        if(EXISTS "${TOKEN_DIR}/gate.owner")
            file(STRINGS "${TOKEN_DIR}/gate.owner" _owner LIMIT_COUNT 1)
            set(_busy "${_busy} (gate: ${_owner})")
        endif()
    elseif(NOT _critical STREQUAL "" AND NOT _mine)
        set(_busy "all ${_open} ${_noun}s open to this folder are taken; ${_noun} ${SLOTS} is reserved for the critical path (${_critical})")
    else()
        set(_busy "all ${SLOTS} ${_noun}s are taken")
    endif()
    # Keep or take a place in the line. A caller that stops here marks its ticket as left.
    if(_queue_on)
        if(MODE STREQUAL "try" OR _waited GREATER_EQUAL MAX_WAIT)
            _ticket_write(l _queue_error)
            _ticket_free()
        elseif(_ticket STREQUAL "")
            _ticket_hold()
            _ticket_write(w _queue_error)
        endif()
        if(NOT _queue_error STREQUAL "")
            _queue_leave()
        endif()
    endif()
    if(MODE STREQUAL "try")
        message(STATUS "build_token: ${_busy} (try mode)")
        cmake_language(EXIT 2)
    endif()
    if(_waited GREATER_EQUAL MAX_WAIT)
        message(STATUS "build_token: no ${_noun} came free in ${MAX_WAIT} s; last reason: ${_busy}")
        _log_wait(timeout "${_busy}")
        cmake_language(EXIT 3)
    endif()
    math(EXPR _report "${_waited} % 300")
    if(_report EQUAL 0)
        message(STATUS "build_token: ${_busy}; waiting (${_waited} s so far)")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 15)
    math(EXPR _waited "${_waited} + 15")
endwhile()

if(NOT _ticket STREQUAL "")
    file(REMOVE "${_ticket}")
    _ticket_free()
endif()
if(_waited GREATER 0)
    _log_wait(taken "${_busy}")
endif()
if(_mine AND _token EQUAL SLOTS)
    message(STATUS "build_token: ${_noun} ${_token}/${SLOTS} taken (reserved for the critical path)")
else()
    message(STATUS "build_token: ${_noun} ${_token}/${SLOTS} taken")
endif()

# The record of who holds the token (see the header).
set(_record "${TOKEN_DIR}/${_file_prefix}-${_token}.owner")
string(REPLACE ";" " " _record_text "${_args}")
string(REGEX REPLACE "[\r\n]" " " _record_text "${_record_text}")
file(WRITE "${_record}" "${_cwd}\n${_record_text}\n")

# Chore C6: run the command under mg_job_run (see the header) from a per-token copy, so a build that relinks the
# runner never finds it in use. No runner found or the copy failed: the command runs directly, as before.
set(_run_under "")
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
            set(_run_under "${_copy}")
        else()
            message(STATUS "build_token: could not copy the job runner (${_crc}); running without it")
        endif()
    else()
        # Chore C17 (2026-12-06): fail closed. Without the runner, children inherit the default error mode and a
        # loader-init failure (0xC0000142 under load) shows a modal dialog on the desktop for every start. Build
        # mg_job_run, set JOB_RUNNER / MG_JOB_RUNNER, or pass -DJOB_RUNNER=OFF to run unwrapped on purpose.
        file(REMOVE "${_record}")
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
        file(REMOVE "${_record}")
        message(STATUS "build_token: ${_noun} ${_token}/${SLOTS} released (exit 1)")
        message(FATAL_ERROR "build_token: the shared compiler cache server is not running with the right settings "
                            "(${_shared_environment}, answer: ${_stats_rc}). Nothing was built. The sharing is on in: "
                            "${_sharing}. To build without it, configure that tree with "
                            "-DMIDIGENESIS_SCCACHE_SHARED=OFF.\n${_stats}${_stats_error}")
    endif()
endif()

cmake_language(EVAL CODE "execute_process(COMMAND \${_run_under} ${_quoted} RESULT_VARIABLE _rc \${_limit_args})")
file(REMOVE "${_record}")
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
