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
