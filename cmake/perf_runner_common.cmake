# Shared helpers of the measurement runners cmake/perf_gate.cmake, cmake/build_timing.cmake and cmake/campaign.cmake
# (MG-864, R6-288); included, defines functions only.
#
# Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard CMake only. Programs run through
# execute_process with a TIMEOUT, wall-clock times come from string(TIMESTAMP), JSON is read and written with
# string(JSON). Nothing here contacts a network, downloads anything or calls an operating-system specific tool.
include_guard(GLOBAL)
cmake_minimum_required(VERSION 3.25)

get_filename_component(PR_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

if(CMAKE_HOST_WIN32)
    set(PR_EXE_SUFFIX ".exe")
    set(PR_PATH_SEP ";")
else()
    set(PR_EXE_SUFFIX "")
    set(PR_PATH_SEP ":")
endif()

# pr_exit(<code>): ends the script with <code> (CMake 3.29+), else with exit 1 for a non-zero code.
function(pr_exit code)
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
        cmake_language(EXIT ${code})
    endif()
    if(NOT code EQUAL 0)
        message(FATAL_ERROR "exit code ${code}")
    endif()
endfunction()

# pr_say(<text>): one console line without a prefix.
function(pr_say text)
    message(NOTICE "${text}")
endfunction()

# pr_refuse(<name> <text>): prints "<name>: REFUSED: <text>" and exits 2 (usage error or refusal; nothing started).
function(pr_refuse name text)
    message(NOTICE "${name}: REFUSED: ${text}")
    pr_exit(2)
endfunction()

# pr_bool(<out> <value>): ON for ON/1/TRUE/YES/Y (any case), else OFF.
function(pr_bool out value)
    string(TOUPPER "${value}" v)
    if(v MATCHES "^(ON|1|TRUE|YES|Y)$")
        set(${out} ON PARENT_SCOPE)
    else()
        set(${out} OFF PARENT_SCOPE)
    endif()
endfunction()

# pr_abs(<var> <base>): rewrites the path in <var> with forward slashes, absolute against <base> when relative.
function(pr_abs var base)
    set(p "${${var}}")
    if(p STREQUAL "")
        return()
    endif()
    file(TO_CMAKE_PATH "${p}" p)
    if(NOT IS_ABSOLUTE "${p}")
        set(p "${base}/${p}")
    endif()
    get_filename_component(p "${p}" ABSOLUTE)
    set(${var} "${p}" PARENT_SCOPE)
endfunction()

# pr_json_string(<out> <text>): <text> as a quoted JSON string.
function(pr_json_string out text)
    string(REPLACE "\\" "\\\\" t "${text}")
    string(REPLACE "\"" "\\\"" t "${t}")
    string(REPLACE "\n" "\\n" t "${t}")
    string(REPLACE "\r" "\\r" t "${t}")
    string(REPLACE "\t" "\\t" t "${t}")
    set(${out} "\"${t}\"" PARENT_SCOPE)
endfunction()

# pr_json_value(<out> <text>): a JSON string, or null for an empty text.
function(pr_json_value out text)
    if("${text}" STREQUAL "")
        set(${out} "null" PARENT_SCOPE)
    else()
        pr_json_string(q "${text}")
        set(${out} "${q}" PARENT_SCOPE)
    endif()
endfunction()

# pr_now_us(<out>): microseconds since the epoch (UTC).
function(pr_now_us out)
    string(TIMESTAMP t "%s.%f" UTC)
    string(REGEX MATCH "^([0-9]+)\\.([0-9]+)$" _ "${t}")
    set(sec "${CMAKE_MATCH_1}")
    string(REGEX REPLACE "^0+([0-9])" "\\1" us "${CMAKE_MATCH_2}")
    math(EXPR v "${sec} * 1000000 + ${us}")
    set(${out} "${v}" PARENT_SCOPE)
endfunction()

# pr_seconds(<out> <start_us> <end_us> <decimals>): elapsed seconds rounded to 1 or 3 decimals (text).
function(pr_seconds out start end decimals)
    math(EXPR d "${end} - ${start}")
    if(d LESS 0)
        set(d 0)
    endif()
    if(decimals EQUAL 3)
        math(EXPR v "(${d} + 500) / 1000")
        math(EXPR whole "${v} / 1000")
        math(EXPR frac "${v} % 1000")
        string(LENGTH "${frac}" n)
        while(n LESS 3)
            set(frac "0${frac}")
            string(LENGTH "${frac}" n)
        endwhile()
    else()
        math(EXPR v "(${d} + 50000) / 100000")
        math(EXPR whole "${v} / 10")
        math(EXPR frac "${v} % 10")
    endif()
    set(${out} "${whole}.${frac}" PARENT_SCOPE)
endfunction()

# pr_utc(<out> <format>): current UTC time in <format>.
function(pr_utc out format)
    string(TIMESTAMP s "${format}" UTC)
    set(${out} "${s}" PARENT_SCOPE)
endfunction()

# pr_timed_out(<out> <result>): TRUE when an execute_process result is not an exit code (stopped at the timeout or
# not startable).
function(pr_timed_out out result)
    if("${result}" MATCHES "^-?[0-9]+$")
        set(${out} FALSE PARENT_SCOPE)
    else()
        set(${out} TRUE PARENT_SCOPE)
    endif()
endfunction()

# pr_git(<out> <dir> <args>...): trimmed stdout of git in <dir>, or "" when git is missing or fails.
function(pr_git out dir)
    find_program(PR_GIT git)
    set(r "")
    if(PR_GIT)
        execute_process(COMMAND "${PR_GIT}" -C "${dir}" ${ARGN} OUTPUT_VARIABLE o ERROR_QUIET RESULT_VARIABLE rc
            TIMEOUT 60)
        if("${rc}" STREQUAL "0")
            string(STRIP "${o}" r)
        endif()
    endif()
    set(${out} "${r}" PARENT_SCOPE)
endfunction()

# pr_qt_bin(<out> <build_dir>): Qt bin folder from the build's CMakeCache.txt (MG_QT_BIN_DIR), or "".
function(pr_qt_bin out build_dir)
    set(r "")
    if(EXISTS "${build_dir}/CMakeCache.txt")
        file(STRINGS "${build_dir}/CMakeCache.txt" lines REGEX "^MG_QT_BIN_DIR:[A-Z]+=")
        if(lines)
            list(GET lines 0 l)
            string(REGEX REPLACE "^MG_QT_BIN_DIR:[A-Z]+=" "" r "${l}")
        endif()
    endif()
    set(${out} "${r}" PARENT_SCOPE)
endfunction()

# pr_logical_processors(<out>): logical processor count of this host.
function(pr_logical_processors out)
    cmake_host_system_information(RESULT n QUERY NUMBER_OF_LOGICAL_CORES)
    set(${out} "${n}" PARENT_SCOPE)
endfunction()

# ---- Round 8 timing samples (MG-1008, R8F28-AC01..AC03) ----

# pr_host_id(<out>): first 16 hex digits of the SHA-256 of the host name and the logical processor count. The host
# name itself is never returned or written.
function(pr_host_id out)
    cmake_host_system_information(RESULT h QUERY HOSTNAME)
    pr_logical_processors(n)
    string(SHA256 d "${h}/${n}")
    string(SUBSTRING "${d}" 0 16 d)
    set(${out} "${d}" PARENT_SCOPE)
endfunction()

# pr_token_dir(<out> <requested>): the machine-wide build-token folder: <requested> when given (NONE passes through),
# else MG_BUILD_TOKEN_DIR, else <main checkout>/.claude/worktrees/build-tokens of this script's repository; "" when
# none exists.
function(pr_token_dir out requested)
    set(d "${requested}")
    if(d STREQUAL "")
        set(d "$ENV{MG_BUILD_TOKEN_DIR}")
    endif()
    if(d STREQUAL "")
        pr_git(common "${PR_REPO_ROOT}" rev-parse --path-format=absolute --git-common-dir)
        if(NOT common STREQUAL "")
            get_filename_component(main "${common}/.." ABSOLUTE)
            set(d "${main}/.claude/worktrees/build-tokens")
        endif()
    endif()
    if(NOT d STREQUAL "NONE" AND NOT IS_DIRECTORY "${d}")
        set(d "")
    endif()
    set(${out} "${d}" PARENT_SCOPE)
endfunction()

# pr_token_probe(<dir> <gate_out> <build_out> <test_out>): tries every existing gate.lock, token-N.lock and
# test-N.lock of <dir> with a zero timeout and releases a lock it got at once (never waits, creates no file). A lock it
# cannot take is held by another process: <gate_out> TRUE/FALSE, <build_out> and <test_out> counts.
function(pr_token_probe dir gate_out build_out test_out)
    set(gate FALSE)
    set(nb 0)
    set(nt 0)
    file(GLOB locks LIST_DIRECTORIES false "${dir}/gate.lock" "${dir}/token-*.lock" "${dir}/test-*.lock")
    foreach(l IN LISTS locks)
        file(LOCK "${l}" GUARD FUNCTION RESULT_VARIABLE r TIMEOUT 0)
        if(r STREQUAL "0")
            file(LOCK "${l}" RELEASE)
            continue()
        endif()
        get_filename_component(n "${l}" NAME)
        if(n STREQUAL "gate.lock")
            set(gate TRUE)
        elseif(n MATCHES "^token-")
            math(EXPR nb "${nb} + 1")
        else()
            math(EXPR nt "${nt} + 1")
        endif()
    endforeach()
    set(${gate_out} ${gate} PARENT_SCOPE)
    set(${build_out} ${nb} PARENT_SCOPE)
    set(${test_out} ${nt} PARENT_SCOPE)
endfunction()

# pr_mtime_us(<out> <file>): modification time in microseconds since the epoch, or "" for a missing file.
function(pr_mtime_us out f)
    if(NOT EXISTS "${f}")
        set(${out} "" PARENT_SCOPE)
        return()
    endif()
    file(TIMESTAMP "${f}" t "%s.%f" UTC)
    string(REGEX MATCH "^([0-9]+)\\.([0-9]+)$" _ "${t}")
    set(sec "${CMAKE_MATCH_1}")
    string(REGEX REPLACE "^0+([0-9])" "\\1" us "${CMAKE_MATCH_2}")
    math(EXPR v "${sec} * 1000000 + ${us}")
    set(${out} "${v}" PARENT_SCOPE)
endfunction()
