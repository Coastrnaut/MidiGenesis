# Chore C11 (2026-12-06) CTest governance.temp_leak: tests leave nothing in the temporary folder. %TEMP% had about
# 200,000 MidiGenesis test leftovers (tens of GB). This driver runs a representative set of tests that used to leak
# (C++ checks with temporary workspaces, the MCP fixture, the job-driven round6-migration self-test, Python harnesses
# with planted git roots) against a private, empty temporary folder (TEMP, TMP and TMPDIR point to <WORK>/tmp) and
# counts what is left there afterwards: the test fails when the count grew (it must stay 0), naming every leftover.
# The private folder keeps other slots and gates, which use the real %TEMP% at the same time, out of the count.
# MG_KEEP_TEMP=1 (keep temporary folders for debugging) skips the count. Commands come from
# `ctest --show-only=json-v1`, so they are exactly the registered ones. cmake -P; CMake only (portable rule).
#
# One entry is expected and not counted: mg_ledger's git-answer cache for this checkout (mg-ledger-cpp-git-<first 16 hex
# of sha256 of the lower-case native checkout path>.json, tools/ledger/validate.cpp). It is one file per real checkout,
# rewritten on each run, so it does not pile up; planted test roots inside the temporary folder get no cache file.
# Chore C49 (2026-12-07): the tests now run with MG_LEDGER_GIT_CACHE=0, so normally no cache file is written at all.
#
#   -DCTEST=<ctest> -DBUILD=<build dir> -DCONFIG=<config or empty> -DWORK=<dir> -DROOT=<checkout>
#   -DTESTS=<regex of test names>
#
# Chore 2026-12-08: it never fails silently. It prints a line when it starts, the time and reason for every rerun test
# that fails (exit code, or the pass expression not found, plus the fixtures that test needs), and one summary line
# naming every failing test and its reason before it stops. The fixtures the rerun tests need (FIXTURES_REQUIRED, for
# example research.r6_e51's oracle export) are declared on governance.temp_leak itself (tests/governance/CMakeLists.txt),
# so ctest runs their setup first even in a filtered run; a run that excludes them (ctest -FS) fails with that reason.
cmake_minimum_required(VERSION 3.28)
message("temp_leak: start (tests ${TESTS})")
foreach(_v CTEST BUILD WORK ROOT TESTS)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "temp_leak.cmake: -D${_v}= is required")
    endif()
endforeach()
if("$ENV{MG_KEEP_TEMP}" STREQUAL "1")
    message("temp_leak: skipped (MG_KEEP_TEMP=1 keeps temporary folders on purpose)")
    message("temp_leak: OK (skipped)")
    return()
endif()

set(tmp "${WORK}/tmp")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${tmp}")
file(GLOB before LIST_DIRECTORIES true "${tmp}/*")
list(LENGTH before n_before)

set(cfg_args "")
if(NOT "${CONFIG}" STREQUAL "")
    set(cfg_args -C "${CONFIG}")
endif()
# -FS/-FC: the listing names only the rerun tests. Without them ctest also listed the fixture setup tests (for example
# evidence.r7_oracle_e51) after the tests that need them, so research.r6_e51 ran before its oracle export existed; the
# setups now run once, before temp_leak, through its own FIXTURES_REQUIRED.
execute_process(COMMAND "${CTEST}" --test-dir "${BUILD}" ${cfg_args} --show-only=json-v1 -R "${TESTS}" -FS ".*" -FC ".*"
                OUTPUT_VARIABLE json RESULT_VARIABLE rc ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "temp_leak: ctest --show-only failed (${rc}): ${err}")
endif()
string(JSON n_tests ERROR_VARIABLE json_err LENGTH "${json}" tests)
if(json_err)
    message(FATAL_ERROR "temp_leak: ctest --show-only=json-v1 gave no test list (${json_err})")
endif()
if(n_tests EQUAL 0)
    message(FATAL_ERROR "temp_leak: no test matches ${TESTS}")
endif()

set(failures "")
set(reasons "")
math(EXPR last "${n_tests} - 1")
foreach(i RANGE ${last})
    string(JSON name GET "${json}" tests ${i} name)
    string(JSON n_cmd LENGTH "${json}" tests ${i} command)
    set(cmd "")
    math(EXPR c_last "${n_cmd} - 1")
    foreach(k RANGE ${c_last})
        string(JSON arg GET "${json}" tests ${i} command ${k})
        list(APPEND cmd "${arg}")
    endforeach()
    # MG_LEDGER_GIT_CACHE=0 (chore C49): mg_ledger's git-answer cache is one file per checkout path; a test planting a
    # root in its build-tree scratch folder would add one for that path. The cache only saves time, so it is off here.
    set(env_args "TEMP=${tmp}" "TMP=${tmp}" "TMPDIR=${tmp}" "MG_LEDGER_GIT_CACHE=0")
    set(cwd "${BUILD}")
    set(pass_re "")
    set(timeout 900)
    set(fixtures "")
    string(JSON n_props ERROR_VARIABLE no_props LENGTH "${json}" tests ${i} properties)
    if(NOT no_props AND n_props GREATER 0)
        math(EXPR p_last "${n_props} - 1")
        foreach(p RANGE ${p_last})
            string(JSON pname GET "${json}" tests ${i} properties ${p} name)
            string(JSON ptype TYPE "${json}" tests ${i} properties ${p} value)
            if(ptype STREQUAL "ARRAY")
                string(JSON n_vals LENGTH "${json}" tests ${i} properties ${p} value)
                set(vals "")
                math(EXPR v_last "${n_vals} - 1")
                foreach(v RANGE ${v_last})
                    string(JSON val GET "${json}" tests ${i} properties ${p} value ${v})
                    string(REPLACE ";" "\\;" val "${val}")
                    list(APPEND vals "${val}")
                endforeach()
            else()
                string(JSON vals GET "${json}" tests ${i} properties ${p} value)
            endif()
            if(pname STREQUAL "ENVIRONMENT")
                # Fix round F2 (2026-12-07): a Windows test PATH value such as "PATH=<qt bin>\;$ENV{PATH}" splits at the
                # unescaped ';' of $ENV{PATH}, so the property holds bare directories after the first element. CTest
                # ignores an element without '='; passed on, `cmake -E env` took the first bare directory as the
                # command ("no such file or directory": cli.r6_journeys, added to the subset by C49). Such elements are
                # skipped here as CTest does, and a ';' inside a value stays escaped so the value is one argument.
                foreach(e IN LISTS vals)
                    if(e MATCHES "^[^=]+=" AND NOT e MATCHES "^(TEMP|TMP|TMPDIR|MG_LEDGER_GIT_CACHE)=")
                        string(REPLACE ";" "\\;" e "${e}")
                        list(PREPEND env_args "${e}")
                    endif()
                endforeach()
            elseif(pname STREQUAL "ENVIRONMENT_MODIFICATION")
                foreach(e IN LISTS vals)
                    string(REPLACE ";" "\\;" e "${e}")
                    list(APPEND env_args --modify "${e}")
                endforeach()
            elseif(pname STREQUAL "WORKING_DIRECTORY")
                set(cwd "${vals}")
            elseif(pname STREQUAL "PASS_REGULAR_EXPRESSION")
                list(GET vals 0 pass_re)
            elseif(pname STREQUAL "TIMEOUT")
                set(timeout "${vals}")
            elseif(pname STREQUAL "FIXTURES_REQUIRED")
                set(fixtures "${vals}")
            endif()
        endforeach()
    endif()
    message("[run ] ${name}")
    string(TIMESTAMP t0 "%s")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${env_args} -- ${cmd} WORKING_DIRECTORY "${cwd}"
                    OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE code TIMEOUT ${timeout})
    string(TIMESTAMP t1 "%s")
    math(EXPR secs "${t1} - ${t0}")
    set(ok TRUE)
    set(why "")
    if(pass_re STREQUAL "")
        if(NOT code EQUAL 0)
            set(ok FALSE)
            set(why "exit ${code}")
        endif()
    elseif(NOT "${out}${err}" MATCHES "${pass_re}")
        set(ok FALSE)
        set(why "exit ${code}, pass expression '${pass_re}' not found")
    endif()
    if(NOT ok AND NOT fixtures STREQUAL "")
        string(REPLACE ";" ", " fx "${fixtures}")
        string(APPEND why "; needs fixtures ${fx} (their setup tests must run first)")
    endif()
    if(NOT ok)
        string(LENGTH "${out}${err}" len)
        set(tail "${out}${err}")
        if(len GREATER 2000)
            math(EXPR from "${len} - 2000")
            string(SUBSTRING "${out}${err}" ${from} 2000 tail)
        endif()
        list(APPEND failures "${name}")
        list(APPEND reasons "${name} (${why})")
        message("[FAIL] ${name} after ${secs} s: ${why}\n${tail}")
    else()
        message("[ ok ] ${name} (${secs} s)")
    endif()
endforeach()

file(GLOB after LIST_DIRECTORIES true RELATIVE "${tmp}" "${tmp}/*")
file(TO_NATIVE_PATH "${ROOT}" root_native)
string(TOLOWER "${root_native}" root_native)
string(SHA256 root_hash "${root_native}")
string(SUBSTRING "${root_hash}" 0 16 root_hash)
set(checkout_cache "mg-ledger-cpp-git-${root_hash}.json")
if(checkout_cache IN_LIST after)
    list(REMOVE_ITEM after "${checkout_cache}")
    message("not counted: ${checkout_cache} (mg_ledger's git-answer cache for this checkout, one file per checkout)")
endif()
list(LENGTH after n_after)
message("temp_leak: ${n_tests} tests; entries in the private temporary folder before ${n_before}, after ${n_after}")
foreach(e IN LISTS after)
    message("LEFT ${e}")
endforeach()
if(failures)
    string(REPLACE ";" "; " reasons "${reasons}")
    message(FATAL_ERROR "temp_leak: the leak count cannot be judged, these tests failed: ${reasons}")
endif()
if(n_after GREATER n_before)
    message(FATAL_ERROR "temp_leak: FAILED (${n_after} entries left in the temporary folder, want ${n_before})")
endif()
file(REMOVE_RECURSE "${WORK}")
message("temp_leak: OK (${n_tests} tests, nothing left in the temporary folder)")
