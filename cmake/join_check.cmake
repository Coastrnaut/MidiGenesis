# Check after each merge into the integration branch (owner decision 446, dialogue A, item A4 / P1; build engineer
# 2026-12-23). The integration builder runs it after every join, before the next one, in a second build tree, so it can
# keep merging in its own tree while the check runs.
#
#   cmake -DSOURCE=<integration worktree> -DBUILD=<second build tree> -DTARGETS=<target;...> -DLOG=<folder>
#         [-DTESTS=<ctest regex of the part's own tests>] [-DPRESET=windows-msvc-ninja] [-DCONFIG=Release]
#         -P cmake/join_check.cmake
#
# Steps, in order; the first failing step ends the check:
#   configure  only when BUILD has no CMakeCache.txt or a CMake file (CMakeLists.txt, *.cmake, CMakePresets.json)
#              changed since the commit of the last green check of this BUILD (the presets keep
#              CMAKE_SUPPRESS_REGENERATION on, so a build never configures by itself)
#   build      TARGETS plus the programs the checks below need (mg_core_tests, midigenesis, midigenesis_ws,
#              midigenesis_ws_mcp, mg_repo_check), -j 5, through the build token. Started in SOURCE, so the
#              integration builder gets the reserved critical-path token when the lead has named SOURCE in
#              critical.owner (cmake/build_token.cmake)
#   lists      ctest -L ^generated-staleness$: the checked-in generated lists (cmake/regen_generated.cmake)
#   tests      ctest -R "^docs\.check$|<TESTS>" -j 8: the docs check and the part's own tests
# Both ctest steps go through the test token, with --timeout 900 per test and no rerun: a check is a first look, the
# gate keeps its own rerun rule.
#
# LOG receives summary.txt (the commit, each step's exit code and seconds, the failed tests) and one log per step.
# Exit codes: 0 green, 1 a test failed, 2 configure or build failed, 3 a tool error, no token within 20 minutes, or a
# step over its time bound (configure 15 min, build 25 min, each test step 20 min; the whole check about 30 min when
# nothing waits for a token). A usage error exits 3 before any step.
# Reads SOURCE's git state; writes only BUILD and LOG. Starts no gate and changes no branch.
# Portable rule: standard CMake only (execute_process); no shell. The build and ctest run inside the MSVC developer
# environment (cmake/msvc_env.cmake), which is a pass-through on other hosts.

cmake_minimum_required(VERSION 3.29)

set(_jc_tools "${CMAKE_CURRENT_LIST_DIR}")
set(_jc_check_targets mg_core_tests midigenesis midigenesis_ws midigenesis_ws_mcp mg_repo_check)

function(_jc_usage msg)
    message("join check: usage error: ${msg}")
    cmake_language(EXIT 3)
endfunction()

foreach(_v SOURCE BUILD TARGETS LOG)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        _jc_usage("-D${_v} is required")
    endif()
endforeach()
if(NOT DEFINED PRESET)
    set(PRESET windows-msvc-ninja)
endif()
if(NOT DEFINED CONFIG)
    set(CONFIG Release)
endif()
if(NOT EXISTS "${SOURCE}/CMakeLists.txt")
    _jc_usage("SOURCE ${SOURCE} is not a source tree")
endif()
find_program(GIT git)
if(NOT GIT)
    _jc_usage("git not found")
endif()
file(MAKE_DIRECTORY "${LOG}")

execute_process(COMMAND "${GIT}" -C "${SOURCE}" rev-parse HEAD RESULT_VARIABLE _r OUTPUT_VARIABLE _jc_commit
    ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT _r EQUAL 0)
    _jc_usage("cannot read the commit of ${SOURCE}")
endif()

set(_jc_summary "join check of ${_jc_commit}\nsource ${SOURCE}\nbuild tree ${BUILD}\n")
set(_jc_last_file "${BUILD}/join_check_last_green.txt")

# _jc_step(name timeout_s cmd...): runs one step with its output in LOG/<name>.log; sets _jc_rc and _jc_s
function(_jc_step name timeout)
    string(TIMESTAMP t0 "%s" UTC)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${SOURCE}" TIMEOUT ${timeout}
        RESULT_VARIABLE rc OUTPUT_FILE "${LOG}/${name}.log" ERROR_FILE "${LOG}/${name}.err.log")
    string(TIMESTAMP t1 "%s" UTC)
    math(EXPR s "${t1} - ${t0}")
    set(_jc_rc "${rc}" PARENT_SCOPE)
    set(_jc_s "${s}" PARENT_SCOPE)
    message("join check: ${name} exit ${rc} after ${s} s")
endfunction()

# _jc_end(code text): writes summary.txt and ends the script with the code
function(_jc_end code text)
    string(APPEND _jc_summary "${text}\nresult: exit ${code}\n")
    file(WRITE "${LOG}/summary.txt" "${_jc_summary}")
    message("join check: ${text} (exit ${code}; summary ${LOG}/summary.txt)")
    cmake_language(EXIT ${code})
endfunction()

# _jc_failed(out log): the names of the failed tests in a ctest log
function(_jc_failed out log)
    set(names "")
    if(EXISTS "${log}")
        file(STRINGS "${log}" lines REGEX "^[ \t]*[0-9]+ - [^ ]+ \\(")
        foreach(l IN LISTS lines)
            string(REGEX REPLACE "^[ \t]*[0-9]+ - ([^ ]+) .*" "\\1" n "${l}")
            list(APPEND names "${n}")
        endforeach()
    endif()
    list(JOIN names " " names)
    set(${out} "${names}" PARENT_SCOPE)
endfunction()

# A step whose wrapper could not run it: the token wrapper's own codes (cmake/build_token.cmake) and a time-out.
function(_jc_tool_error rc out)
    set(t OFF)
    if(NOT rc MATCHES "^[0-9]+$" OR rc EQUAL 3 OR rc EQUAL 4 OR rc EQUAL 5 OR rc EQUAL 124)
        set(t ON)
    endif()
    set(${out} ${t} PARENT_SCOPE)
endfunction()

set(_jc_env "${CMAKE_COMMAND}" -P "${_jc_tools}/msvc_env.cmake" --)
set(_jc_build_token "${CMAKE_COMMAND}" -DMAX_WAIT=1200 -P "${_jc_tools}/build_token.cmake" --)
set(_jc_test_token "${CMAKE_COMMAND}" -DPOOL=test -DMAX_WAIT=1200 -P "${_jc_tools}/build_token.cmake" --)

# ---- configure (only when needed)
set(_jc_configure ON)
if(EXISTS "${BUILD}/CMakeCache.txt" AND EXISTS "${_jc_last_file}")
    file(STRINGS "${_jc_last_file}" _jc_last LIMIT_COUNT 1)
    execute_process(COMMAND "${GIT}" -C "${SOURCE}" diff --name-only "${_jc_last}" HEAD
        RESULT_VARIABLE _r OUTPUT_VARIABLE _changed ERROR_QUIET)
    if(_r EQUAL 0 AND NOT _changed MATCHES "(^|\n)([^\n]*/)?(CMakeLists\\.txt|[^\n/]*\\.cmake|CMakePresets\\.json)(\n|$)")
        set(_jc_configure OFF)
    endif()
endif()
if(_jc_configure)
    _jc_step(configure 900 ${_jc_env} "${CMAKE_COMMAND}" --preset "${PRESET}" -S "${SOURCE}" -B "${BUILD}")
    string(APPEND _jc_summary "configure: exit ${_jc_rc}, ${_jc_s} s\n")
    if(NOT _jc_rc STREQUAL "0")
        _jc_tool_error("${_jc_rc}" _t)
        if(_t AND NOT _jc_rc MATCHES "^[0-9]+$")
            _jc_end(3 "configure did not finish: ${_jc_rc}")
        endif()
        _jc_end(2 "configure failed")
    endif()
else()
    string(APPEND _jc_summary "configure: not needed (no CMake file changed since ${_jc_last})\n")
endif()

# ---- build
set(_jc_targets ${TARGETS} ${_jc_check_targets})
list(REMOVE_DUPLICATES _jc_targets)
_jc_step(build 1500 ${_jc_env} ${_jc_build_token} "${CMAKE_COMMAND}" --build "${BUILD}" --config "${CONFIG}" -j 5
    --target ${_jc_targets})
string(APPEND _jc_summary "build: exit ${_jc_rc}, ${_jc_s} s, targets ${_jc_targets}\n")
if(NOT _jc_rc STREQUAL "0")
    _jc_tool_error("${_jc_rc}" _t)
    if(_t)
        _jc_end(3 "build did not run: exit ${_jc_rc} (no token, refused or over its time bound)")
    endif()
    _jc_end(2 "build failed")
endif()

# ---- lists and tests
set(_jc_ctest "${CMAKE_CTEST_COMMAND}" --test-dir "${BUILD}" -C "${CONFIG}" --timeout 900 --output-on-failure)
_jc_step(lists 1200 ${_jc_env} ${_jc_test_token} ${_jc_ctest} -j 8 -L "^generated-staleness$")
_jc_failed(_f1 "${LOG}/lists.log")
string(APPEND _jc_summary "lists: exit ${_jc_rc}, ${_jc_s} s, failed: ${_f1}\n")
set(_jc_lists_rc "${_jc_rc}")
set(_jc_regex "^docs\\.check$")
if(DEFINED TESTS AND NOT TESTS STREQUAL "")
    set(_jc_regex "${_jc_regex}|${TESTS}")
endif()
_jc_step(tests 1200 ${_jc_env} ${_jc_test_token} ${_jc_ctest} -j 8 -R "${_jc_regex}")
_jc_failed(_f2 "${LOG}/tests.log")
string(APPEND _jc_summary "tests (${_jc_regex}): exit ${_jc_rc}, ${_jc_s} s, failed: ${_f2}\n")

foreach(_rc IN ITEMS "${_jc_lists_rc}" "${_jc_rc}")
    _jc_tool_error("${_rc}" _t)
    if(_t)
        _jc_end(3 "a test step did not run: exit ${_rc} (no token or over its time bound)")
    endif()
endforeach()
if(NOT _jc_lists_rc STREQUAL "0" OR NOT _jc_rc STREQUAL "0")
    _jc_end(1 "red: ${_f1} ${_f2}")
endif()
file(WRITE "${_jc_last_file}" "${_jc_commit}\n")
_jc_end(0 "green")
