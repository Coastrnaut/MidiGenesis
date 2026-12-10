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
#     governance.r8_test_families (tests/governance/r8/test_families.cmake), so a declared case that is not
#     registered fails by name and count.
include_guard(GLOBAL)

set(MG_TEST_TEMP_ROOT "${CMAKE_BINARY_DIR}/test-temp")
set(MG_TEST_FAMILIES_LIST "${CMAKE_BINARY_DIR}/test-families.tsv")
file(MAKE_DIRECTORY "${MG_TEST_TEMP_ROOT}")
file(WRITE "${MG_TEST_FAMILIES_LIST}" "family\tcase\ttest\ttemp\n")

add_test(NAME governance.r8_test_temp_reset
    COMMAND ${CMAKE_COMMAND} -DMODE=reset "-DDIR=${MG_TEST_TEMP_ROOT}"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/r8/test_families.cmake")
set_tests_properties(governance.r8_test_temp_reset PROPERTIES
    FIXTURES_SETUP mg_test_temp LABELS governance TIMEOUT 120
    PASS_REGULAR_EXPRESSION "test temp reset: removed [0-9]+ entries")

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
