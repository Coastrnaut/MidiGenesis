# MG-1169: the glossary and jargon check (mg_repo_check jargon, tools/repo_check/checks/jargon.cpp).
#   docs.jargon_check           the real tree: every abbreviation in the docs of maintained-docs.txt resolves to
#                               docs/glossary.md or to a definition at its first use; every listed README opens with
#                               "What this is:" and "How to run it:" and has no pattern in that first section.
#   docs.jargon_check_negative  the planted tree planted/: each planted case must fail, naming its file and line.
#   docs.jargon_check_selftest  the check's own planted cases (mg_repo_check jargon --self-test).
# Script mode (the negative test): cmake -DREPO_CHECK=<mg_repo_check> -DSRC=<repo root> -P jargon.cmake
cmake_minimum_required(VERSION 3.25)

if(NOT CMAKE_SCRIPT_MODE_FILE)
    add_test(NAME docs.jargon_check COMMAND "$<TARGET_FILE:mg_repo_check>" jargon --root "${PROJECT_SOURCE_DIR}")
    set_tests_properties(docs.jargon_check PROPERTIES LABELS docs TIMEOUT 60
        PASS_REGULAR_EXPRESSION "jargon: 0 findings in")
    add_test(NAME docs.jargon_check_negative COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
        "-DSRC=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_LIST_FILE}")
    set_tests_properties(docs.jargon_check_negative PROPERTIES LABELS docs TIMEOUT 60
        PASS_REGULAR_EXPRESSION "jargon negative: OK")
    add_test(NAME docs.jargon_check_selftest COMMAND "$<TARGET_FILE:mg_repo_check>" jargon --self-test
        --root "${PROJECT_SOURCE_DIR}")
    set_tests_properties(docs.jargon_check_selftest PROPERTIES LABELS docs TIMEOUT 60
        PASS_REGULAR_EXPRESSION "jargon self-test: OK")
    return()
endif()

set(_planted "${SRC}/tests/docs/jargon/planted")
execute_process(COMMAND "${REPO_CHECK}" jargon --root "${_planted}" --list list.txt --glossary glossary.md
                --allowed allowed.txt RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
string(REPLACE "\r\n" "\n" _out "${_out}")
if(NOT _rc EQUAL 1)
    message(FATAL_ERROR "jargon negative: exit ${_rc}, want 1 (findings):\n${_out}${_err}")
endif()
# each planted case: the file, the line and the rule that must be named
foreach(_want
        "undefined.md:3: undefined-abbreviation: QZX"
        "pattern/README.md:5: readme-regex:"
        "list.txt:6: missing-listed-path: missing/README.md")
    string(FIND "${_out}" "${_want}" _at)
    if(_at EQUAL -1)
        message(FATAL_ERROR "jargon negative: planted case not reported: '${_want}' in:\n${_out}")
    endif()
endforeach()
message(STATUS "jargon negative: OK")
