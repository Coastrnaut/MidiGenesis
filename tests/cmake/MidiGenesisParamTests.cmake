# MG-1034 (R8F24-AC02/AC03): test families declared once, each case its own CTest with its own temporary folder.
#
#   mg_param_tests(FAMILY <family> NAME <pattern> CASES <case>... COMMAND <arg>...
#                  [PASS_REGULAR_EXPRESSION <re>] [TIMEOUT <seconds>] [ENVIRONMENT <VAR=value>...])
#
# `@CASE@` is replaced by the case in NAME, every COMMAND argument, the pass pattern and ENVIRONMENT. Each case gets
#   - add_test(NAME <name> COMMAND <args>) with the given pass pattern and timeout (as a hand-written registration);
#   - ENVIRONMENT TEMP, TMP and TMPDIR = <build>/test-temp/<name> (created at configure time), then the given entries;
#   - FIXTURES_REQUIRED mg_test_temp: governance.r8_test_temp_reset empties every case folder before the cases run;
#   - one row in <build>/test-families.tsv (family, case, test, temp), checked against the registered tests by
#     governance.r8_test_families (tests/governance/repo_structure/test_families.cmake), so a declared case that is not
#     registered fails by name and count.
include_guard(GLOBAL)

set(MG_TEST_TEMP_ROOT "${CMAKE_BINARY_DIR}/test-temp")
set(MG_TEST_FAMILIES_LIST "${CMAKE_BINARY_DIR}/test-families.tsv")
file(MAKE_DIRECTORY "${MG_TEST_TEMP_ROOT}")
file(WRITE "${MG_TEST_FAMILIES_LIST}" "family\tcase\ttest\ttemp\n")

# MG-1199: the reset also writes <build>/temp-leak/invocation.start (run id and time), the marker governance.temp_leak
# compares the subjects' "ran" stamps with.
set(MG_TEST_STAMP_DIR "${CMAKE_BINARY_DIR}/temp-leak")
add_test(NAME governance.r8_test_temp_reset
    COMMAND ${CMAKE_COMMAND} -DMODE=reset "-DDIR=${MG_TEST_TEMP_ROOT}" "-DSTAMP_DIR=${MG_TEST_STAMP_DIR}"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_families.cmake")
set_tests_properties(governance.r8_test_temp_reset PROPERTIES
    FIXTURES_SETUP mg_test_temp LABELS governance TIMEOUT 120)  # judged by its exit code

function(mg_param_tests)
    cmake_parse_arguments(PARSE_ARGV 0 P "" "FAMILY;NAME;PASS_REGULAR_EXPRESSION;TIMEOUT"
                          "CASES;COMMAND;ENVIRONMENT")
    if(NOT P_FAMILY OR NOT P_NAME OR NOT P_CASES OR NOT P_COMMAND)
        message(FATAL_ERROR "mg_param_tests: FAMILY, NAME, CASES and COMMAND are required")
    endif()
    if(NOT P_NAME MATCHES "@CASE@")
        message(FATAL_ERROR "mg_param_tests(${P_FAMILY}): NAME must contain @CASE@")
    endif()
    foreach(_case IN LISTS P_CASES)
        string(REPLACE "@CASE@" "${_case}" _name "${P_NAME}")
        set(_cmd "")
        foreach(_a IN LISTS P_COMMAND)
            string(REPLACE "@CASE@" "${_case}" _a "${_a}")
            list(APPEND _cmd "${_a}")
        endforeach()
        add_test(NAME ${_name} COMMAND ${_cmd})
        set(_dir "${MG_TEST_TEMP_ROOT}/${_name}")
        file(MAKE_DIRECTORY "${_dir}")
        set(_env "TEMP=${_dir}" "TMP=${_dir}" "TMPDIR=${_dir}")
        foreach(_e IN LISTS P_ENVIRONMENT)
            string(REPLACE "@CASE@" "${_case}" _e "${_e}")
            list(APPEND _env "${_e}")
        endforeach()
        set_property(TEST ${_name} PROPERTY ENVIRONMENT "${_env}")
        set_property(TEST ${_name} PROPERTY FIXTURES_REQUIRED mg_test_temp)
        if(DEFINED P_PASS_REGULAR_EXPRESSION)
            string(REPLACE "@CASE@" "${_case}" _re "${P_PASS_REGULAR_EXPRESSION}")
            set_property(TEST ${_name} PROPERTY PASS_REGULAR_EXPRESSION "${_re}")
        endif()
        if(P_TIMEOUT)
            set_property(TEST ${_name} PROPERTY TIMEOUT ${P_TIMEOUT})
        endif()
        file(APPEND "${MG_TEST_FAMILIES_LIST}" "${P_FAMILY}\t${_case}\t${_name}\t${_dir}\n")
    endforeach()
endfunction()

# MG-1199: the temp_leak subjects (tests/governance/CMakeLists.txt, governance.temp_leak and governance.temp_leak_extended).
# Each subject runs once in the normal suite with its own temporary root <build>/test-temp/<name> and leaves a "ran"
# stamp; the check judges those roots instead of running the subjects again. The lists live here because the subjects
# are registered in many files, all included after this one.
set(MG_TEMP_LEAK_SUBJECTS core.r6_studio_plan_apply core.round5_journeys core.mcp_usability_standalone core.melody_guards
    governance.r6_repo_check_helpers governance.r6_ledger_cpp_roundtrip core.mcp_authoring_standalone core.mcp_standalone
    mcp.end_to_end cli.r6_journeys core.r6_theory_voice_checkers
    governance.repo_check_helpers_shard2 governance.repo_check_helpers_shard3)
# The four comparison tests left the folder of their old side at every run until MG-4426 (r7_e04_old_..., 117 folders).
set(MG_TEMP_LEAK_EXTENDED_SUBJECTS research.r6_e51 research.r7_equiv_e04 research.r7_equiv_e50 research.r7_equiv_e56
    research.r7_equiv_e58)

# mg_test_stamp_command(<test> <out var> <command> [args...])
# Sets <out var> to the command to register for <test>: for a temp_leak subject (CMake 3.29 or newer, which the stamp
# runner needs) the command is run through tests/cmake/mg_test_stamp_run.cmake, which passes the output and the exact
# exit code through and writes <build>/temp-leak/<test>.ran; any other test gets its command unchanged. A first
# argument that names a target or a test runner (mg_core_tests, ...) becomes $<TARGET_FILE:...>, because add_test resolves
# a target name only in first place.
function(mg_test_stamp_command test out_var)
    set(cmd ${ARGN})
    if(CMAKE_VERSION VERSION_LESS 3.29 OR NOT (test IN_LIST MG_TEMP_LEAK_SUBJECTS OR test IN_LIST MG_TEMP_LEAK_EXTENDED_SUBJECTS))
        set(${out_var} "${cmd}" PARENT_SCOPE)
        return()
    endif()
    # The command is handled as a list from here on, which would split an argument that contains a semicolon.
    math(EXPR last "${ARGC} - 1")
    foreach(i RANGE 2 ${last})
        if("${ARGV${i}}" MATCHES ";")
            message(FATAL_ERROR "mg_test_stamp_command(${test}): the argument '${ARGV${i}}' contains a semicolon and "
                                "would reach the test split; pass it in another form")
        endif()
    endforeach()
    list(GET cmd 0 first)
    if(TARGET "${first}" OR first IN_LIST MG_TEST_RUNNERS)  # the runners are created at the end of tests/
        list(REMOVE_AT cmd 0)
        list(PREPEND cmd "$<TARGET_FILE:${first}>")
    endif()
    set(${out_var} "${CMAKE_COMMAND}" "-DSTAMP_DIR=${MG_TEST_STAMP_DIR}" "-DTEST=${test}"
        -P "${PROJECT_SOURCE_DIR}/tests/cmake/mg_test_stamp_run.cmake" -- ${cmd} PARENT_SCOPE)
endfunction()
