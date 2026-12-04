# Driver of the independent metric-family oracle (MG-843, R6-267), CMake script mode:
#   cmake -DORACLE=<mg_oracle_metric_family> -DTOOL=<mg_core_tests> -DPROGRAM=metric_tool -DWORK=<dir>
#         -DMODE=run|parity [-DBASELINE=<parity-baseline.json>] -P MetricFamilyOracle.cmake
# The oracle writes its analytic clips and the list of product steps (plan.txt); this driver runs every product step
# with execute_process (timeout per step; a failing step stops the run and names the step), then
#   MODE=run:    runs `oracle check` (its summary line is the CTest pass expression of oracle.metric_families);
#   MODE=parity: proves the recorded value count and the planted-defect detection (governance.r6_oracle_metric_family_parity).
# Portable: standard CMake only, no cmd or powershell.
cmake_minimum_required(VERSION 3.25)

foreach(v ORACLE TOOL PROGRAM WORK MODE)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "MetricFamilyOracle.cmake: -D${v}= is required")
    endif()
endforeach()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${ORACLE}" plan "${WORK}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "metric family oracle: step 'plan' failed (${rc}): ${out}${err}")
endif()
file(STRINGS "${WORK}/plan.txt" steps)
set(n 0)
foreach(step IN LISTS steps)
    string(REPLACE "\t" ";" parts "${step}")
    list(POP_FRONT parts outfile)
    if(outfile STREQUAL "-")
        execute_process(COMMAND "${TOOL}" ${PROGRAM} ${parts} RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err TIMEOUT 300)
    else()
        execute_process(COMMAND "${TOOL}" ${PROGRAM} ${parts} RESULT_VARIABLE rc OUTPUT_FILE "${WORK}/${outfile}"
            ERROR_VARIABLE err TIMEOUT 300)
    endif()
    if(NOT rc STREQUAL "0")
        string(REPLACE ";" " " shown "${parts}")
        message(FATAL_ERROR "metric family oracle: product step '${PROGRAM} ${shown}' failed (${rc}): ${err}")
    endif()
    math(EXPR n "${n} + 1")
endforeach()
message("metric family oracle: ${n} product steps done")

if(MODE STREQUAL "run")
    execute_process(COMMAND "${ORACLE}" check "${WORK}" RESULT_VARIABLE rc TIMEOUT 600)
    if(NOT rc STREQUAL "0")
        message(FATAL_ERROR "metric family oracle: check failed (${rc})")
    endif()
    return()
endif()

if(NOT MODE STREQUAL "parity")
    message(FATAL_ERROR "MetricFamilyOracle.cmake: unknown MODE ${MODE}")
endif()

file(READ "${BASELINE}" baseline)
string(JSON want_checked GET "${baseline}" checked)
string(JSON want_fixtures GET "${baseline}" fixtures)
set(passed 0)
set(failures "")

function(oracle_check out_rc out_text)
    execute_process(COMMAND "${ORACLE}" check ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 600)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
endfunction()

# (a) clean tree: recorded count, 0 mismatches
oracle_check(rc text "${WORK}")
message("--- (a) clean ---\n${text}")
if(rc STREQUAL "0" AND text MATCHES "metric_family_oracle: ([0-9]+) values checked over ([0-9]+) fixtures, 0 mismatches")
    if(CMAKE_MATCH_1 STREQUAL want_checked AND CMAKE_MATCH_2 STREQUAL want_fixtures)
        math(EXPR passed "${passed} + 1")
    else()
        list(APPEND failures "(a) ${CMAKE_MATCH_1} values over ${CMAKE_MATCH_2} fixtures, recorded ${want_checked} over ${want_fixtures}")
    endif()
else()
    list(APPEND failures "(a) clean run failed (exit ${rc})")
endif()

# (b) planted beyond-tolerance difference is detected
oracle_check(rc text "${WORK}" --perturb c_major_song:pitch.range_semitones:1e-6)
message("--- (b) beyond tolerance ---\n${text}")
if(rc STREQUAL "1" AND text MATCHES "c_major_song: pitch.range_semitones oracle=" AND text MATCHES "fixtures, 1 mismatches")
    math(EXPR passed "${passed} + 1")
else()
    list(APPEND failures "(b) planted 1e-6 difference not reported as exactly 1 mismatch (exit ${rc})")
endif()

# (c) planted within-tolerance difference is accepted
oracle_check(rc text "${WORK}" --perturb c_major_song:pitch.range_semitones:1e-12)
message("--- (c) within tolerance ---\n${text}")
if(rc STREQUAL "0" AND text MATCHES "fixtures, 0 mismatches")
    math(EXPR passed "${passed} + 1")
else()
    list(APPEND failures "(c) planted 1e-12 difference was not accepted (exit ${rc})")
endif()

# (d) planted unknown/known flip is detected
oracle_check(rc text "${WORK}" --flip-unknown c_major_song:pitch.range_semitones)
message("--- (d) unknown flip ---\n${text}")
if(rc STREQUAL "1" AND text MATCHES "c_major_song: pitch.range_semitones oracle=" AND text MATCHES "fixtures, 1 mismatches")
    math(EXPR passed "${passed} + 1")
else()
    list(APPEND failures "(d) unknown flip not reported as exactly 1 mismatch (exit ${rc})")
endif()

# (e) unreadable product output fails with exit 2 and names the file
set(broken "${WORK}-missing")
file(REMOVE_RECURSE "${broken}")
file(MAKE_DIRECTORY "${broken}")
file(WRITE "${broken}/fixtures.txt" "c_major_song\n")
oracle_check(rc text "${broken}")
message("--- (e) missing product output ---\n${text}")
if(rc STREQUAL "2" AND text MATCHES "c_major_song.json")
    math(EXPR passed "${passed} + 1")
else()
    list(APPEND failures "(e) missing product output did not fail with exit 2 naming the file (exit ${rc})")
endif()

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "oracle metric family parity failed:\n  ${f}")
endif()
message("oracle metric family parity: ${passed}/5 cases")
