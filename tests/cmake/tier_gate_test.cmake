# MG-1014 (Round 8 F26, R8F26-AC05 full gate, R8F26-AC06 extended): the full gate tier finds what a fast run misses,
# the gate's single rerun does not mask a deterministic failure, a rerun-only pass is reported as flaky by the gate's
# own parser, and an unavailable extended check is reported as not run (specs/1014-mg-1014-test-tiers, build.tier_gate).
#   cmake -DSOURCE=<repo> -DWORK=<dir> [-DMAKE_PROGRAM=<ninja>] -P tier_gate_test.cmake
# Planted project (LANGUAGES NONE): governance.qt_free_core passes (a name on the gate list of tests/gate_scope.cmake,
# whose configure refuses an unlisted governance or docs name; the planted command is only `cmake -E true`);
# core.critical always fails (unrelated to the fast set);
# core.flaky fails on its first run and passes on the second (counter file under WORK); sanitizer.asan is declared
# with mg_tier_unavailable(... REASON ... FOLLOWUP MG-1094).
# The known-flaky check evaluates the _gate_known_flaky function text read from cmake/gate.cmake (gate.cmake itself is
# not run and not changed). Everything is written under WORK. Prints `tier_gate: OK` last.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "tier_gate: ${v} is required")
    endif()
endforeach()
file(TO_CMAKE_PATH "${SOURCE}" SOURCE)
file(TO_CMAKE_PATH "${WORK}" WORK)
# MAKE_PROGRAM selects Ninja only when it is a ninja program: under a Visual Studio build CMAKE_MAKE_PROGRAM is
# MSBuild.exe, and `-G Ninja` with MSBuild failed the probe, so every Visual Studio gate skipped this test.
# Any other host uses CMake's default generator; planted ctest runs pass `-C Debug` (tests are configure-only, and a
# multi-config generator lists them only for a named configuration; a single-config one ignores it).
set(gen_args "")
if(MAKE_PROGRAM AND EXISTS "${MAKE_PROGRAM}")
    get_filename_component(_mp_name "${MAKE_PROGRAM}" NAME_WE)
    string(TOLOWER "${_mp_name}" _mp_name)
    if(_mp_name STREQUAL "ninja")
        set(gen_args -G Ninja "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}")
    endif()
endif()
set(planted_cfg -C Debug)
file(REMOVE_RECURSE "${WORK}")
set(fails 0)
# No compiler is needed (planted projects are LANGUAGES NONE, so -DCXX/-DGENERATOR are not used); a host where no
# generator can configure one is SKIPPED, never a pass.
file(MAKE_DIRECTORY "${WORK}/probe")
file(WRITE "${WORK}/probe/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)
project(probe LANGUAGES NONE)
")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${WORK}/probe" -B "${WORK}/probe/build" ${gen_args}
                RESULT_VARIABLE _probe_rc OUTPUT_QUIET ERROR_QUIET)
if(NOT _probe_rc EQUAL 0)
    message("SKIPPED: no CMake generator can configure a planted project on this host")
    return()
endif()
macro(_tg_fail text)
    message("tier_gate: FAIL ${text}")
    math(EXPR fails "${fails} + 1")
endmacro()

set(src "${WORK}/src")
set(bld "${WORK}/build")
file(MAKE_DIRECTORY "${src}")
file(WRITE "${src}/flaky.cmake" "if(EXISTS \"\${COUNTER}\")
    message(\"flaky: second run passes\")
    return()
endif()
file(WRITE \"\${COUNTER}\" \"1\")
message(FATAL_ERROR \"flaky: first run fails\")
")
file(WRITE "${src}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.25)
project(planted_tier_gate LANGUAGES NONE)
enable_testing()
include(\"${SOURCE}/tests/tiers.cmake\")
add_test(NAME governance.qt_free_core COMMAND \${CMAKE_COMMAND} -E true)
add_test(NAME core.critical COMMAND \${CMAKE_COMMAND} -E false)
add_test(NAME core.flaky COMMAND \${CMAKE_COMMAND} \"-DCOUNTER=${WORK}/flaky.counter\" -P \"${src}/flaky.cmake\")
mg_tier_unavailable(sanitizer.asan REASON \"no ASan runtime on this host\" FOLLOWUP MG-1094)
")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${src}" -B "${bld}" ${gen_args}
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "tier_gate: planted project did not configure (${rc}): ${o}${e}")
endif()

# AC05 (1): the fast tier passes and does not run the unrelated critical test
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" ${planted_cfg} -L "^tier_fast$" WORKING_DIRECTORY "${bld}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc EQUAL 0 OR "${o}" MATCHES "core[.]critical" OR NOT "${o}" MATCHES "governance[.]qt_free_core")
    _tg_fail("fast tier (${rc}): ${o}${e}")
else()
    message("tier_gate: AC05 fast tier passes without the unrelated test")
endif()

# AC05 (2, 3): the full gate tier with the gate's single rerun fails on core.critical; core.flaky is a rerun-only pass
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" ${planted_cfg} -L "^tier_gate$" --repeat until-pass:2 WORKING_DIRECTORY "${bld}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
set(run "${WORK}/run")
file(MAKE_DIRECTORY "${run}")
file(WRITE "${run}/test-release.log" "${o}${e}")
if(rc EQUAL 0 OR NOT "${o}" MATCHES "core[.]critical[^\n]*[*][*][*]Failed")
    _tg_fail("gate tier did not fail on core.critical (${rc}): ${o}${e}")
else()
    message("tier_gate: AC05 gate tier fails on the unrelated critical test despite one rerun")
endif()
file(READ "${SOURCE}/cmake/gate.cmake" gate_text)
string(FIND "${gate_text}" "function(_gate_known_flaky" a)
if(a EQUAL -1)
    _tg_fail("cmake/gate.cmake has no _gate_known_flaky function")
else()
    string(SUBSTRING "${gate_text}" ${a} -1 tail)
    string(FIND "${tail}" "endfunction()" b)
    math(EXPR b "${b} + 13")
    string(SUBSTRING "${tail}" 0 ${b} fn)
    cmake_language(EVAL CODE "${fn}")
    _gate_known_flaky("${run}")
    set(flaky "")
    if(EXISTS "${run}/known-flaky.txt")
        file(STRINGS "${run}/known-flaky.txt" flaky)
    endif()
    if(NOT "core.flaky" IN_LIST flaky OR "core.critical" IN_LIST flaky)
        _tg_fail("known-flaky lists [${flaky}], expected core.flaky only; log ${run}/test-release.log")
    else()
        message("tier_gate: AC05 rerun-only pass reported as flaky by the gate's parser [${flaky}]")
    endif()
endif()

# AC06: the unavailable extended check is not run, not passed, and its reason and follow-up are recorded
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" ${planted_cfg} -L "^tier_extended$" WORKING_DIRECTORY "${bld}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT "${o}" MATCHES "sanitizer[.]asan[^\n]*Not Run" OR "${o}" MATCHES "sanitizer[.]asan[^\n]*  Passed")
    _tg_fail("extended tier did not report sanitizer.asan as not run (${rc}): ${o}${e}")
else()
    message("tier_gate: AC06 unavailable check reported as not run")
endif()
set(un "")
if(EXISTS "${bld}/tiers/unavailable.txt")
    file(READ "${bld}/tiers/unavailable.txt" un)
endif()
if(NOT un MATCHES "sanitizer[.]asan\tno ASan runtime on this host\tMG-1094")
    _tg_fail("unavailable.txt lacks the declaration: [${un}]")
else()
    message("tier_gate: AC06 reason and follow-up recorded")
endif()

if(fails GREATER 0)
    message(FATAL_ERROR "tier_gate: ${fails} failure(s)")
endif()
file(REMOVE_RECURSE "${WORK}")
message("tier_gate: OK")
