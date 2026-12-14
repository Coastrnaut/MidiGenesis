# MG-1016 (the refactor plan F31-B): planted self-test of invariant_map.cmake (FR-004).
#   cmake -DREPO=<repo root> -DWORK=<scratch dir> -P invariant_map_selftest.cmake
# Each planted map (a copy of the committed invariants.tsv with one change) must fail naming the entry and field; the
# committed map must pass against a planted list of registered tests. The scratch folder is removed at the end.
cmake_minimum_required(VERSION 3.25)
if(NOT DEFINED REPO OR NOT DEFINED WORK)
    message(FATAL_ERROR "invariant_map_selftest: -DREPO and -DWORK are required")
endif()
set(_check "${CMAKE_CURRENT_LIST_DIR}/invariant_map.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(READ "${CMAKE_CURRENT_LIST_DIR}/invariants.tsv" _base)
string(REPLACE "\r" "" _base "${_base}")

# The planted list of registered tests: every test the committed map names.
string(REGEX MATCHALL "\t(native-new|retained|harness)\t[^\t]+" _named "${_base}")
set(_list "")
foreach(n IN LISTS _named)
    string(REGEX REPLACE "^\t[a-z-]+\t" "" n "${n}")
    string(APPEND _list "${n}\n")
endforeach()
file(WRITE "${WORK}/tests.txt" "${_list}")

set(_bad 0)
# run_case(<name> <map text> <expected regex or OK>)
function(run_case name text expect)
    file(WRITE "${WORK}/${name}.tsv" "${text}")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DREPO=${REPO}" "-DMAP=${WORK}/${name}.tsv"
                            "-DTESTS_FILE=${WORK}/tests.txt" -P "${_check}"
                    OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
    set(all "${out}${err}")
    if(expect STREQUAL "OK")
        if(rc EQUAL 0 AND all MATCHES "r8_invariant_map: OK")
            message("ok   ${name}")
            return()
        endif()
    elseif(NOT rc EQUAL 0 AND all MATCHES "${expect}")
        message("ok   ${name}")
        return()
    endif()
    message("FAIL ${name}: expected '${expect}', rc ${rc}: ${all}")
    math(EXPR n "${_bad} + 1")
    set(_bad ${n} PARENT_SCOPE)
endfunction()

# plant(<out var> <old text> <new text>): one exact replacement in the base map, which must occur.
function(plant out old new)
    string(FIND "${_base}" "${old}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "invariant_map_selftest: planting text not found: ${old}")
    endif()
    string(REPLACE "${old}" "${new}" t "${_base}")
    set(${out} "${t}" PARENT_SCOPE)
endfunction()

run_case(committed "${_base}" "OK")

string(REGEX REPLACE "E05\t[^\n]*\n" "" t "${_base}")
run_case(uncovered "${t}" "FAIL E05 entry: no map row")

run_case(unknown_entry "${_base}E99\tx\tharness\tresearch.r6_e01\t-\tMG-1085\t-\n" "FAIL E99 entry: not a crosswalk id")

plant(t "E01\tstudio output identical across repeated runs\tretained" "E01\tstudio output identical across repeated runs\tbogus")
run_case(unknown_kind "${t}" "FAIL E01 kind")

plant(t "retained\tcli.r6_studio_deterministic" "retained\t-")
run_case(retained_without_test "${t}" "FAIL E01 test: a retained row must name")

plant(t "pending\t-\t-\tMG-1085 (X06" "pending\tresearch.r6_e08\t-\tMG-1085 (X06")
run_case(pending_with_test "${t}" "FAIL E08 test: a pending row names no test")

plant(t "retained\tcli.r6_studio_deterministic" "retained\tcore.no_such_test")
run_case(unregistered "${t}" "FAIL E01 test: 'core.no_such_test' is not a registered test")

plant(t "native-new\tevidence.r8_inv_step_loops" "native-new\tcore.r6_mock_provider")
run_case(native_not_ours "${t}" "FAIL E17 test: 'core.r6_mock_provider' is not one of")

plant(t "retained\tcli.r6_studio_deterministic" "retained\tresearch.r6_e01")
run_case(retained_names_harness "${t}" "FAIL E01 test: a retained row may not name the entry harness")

plant(t "harness\tresearch.r6_e01" "harness\tcore.r6_mock_provider")
run_case(harness_not_r6 "${t}" "FAIL E01 test: a harness row names a research.r6_")

plant(t "notes identical per seed" "notes<SEMICOLON> identical per seed")
string(REPLACE "<SEMICOLON>" ";" t "${t}")
run_case(forbidden_char "${t}" "FAIL E01 invariant: forbidden character")

file(REMOVE_RECURSE "${WORK}")
if(_bad GREATER 0)
    message(FATAL_ERROR "invariant_map_selftest: ${_bad} case(s) failed")
endif()
message("r8_invariant_map_selftest: OK 11 cases")
