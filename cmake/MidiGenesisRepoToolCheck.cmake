# mg_add_repo_tool_check: register a repository check that reads the output of a program built here (MG-845, R6-269).
#
#   mg_add_repo_tool_check(NAME <ctest name> CHECK <subcommand> TOOL <program or $<TARGET_FILE:...>>
#                          [TOOL_ARGS <arg> ...] [ARGS <arg> ...] [ADD_REVISION] [ADD_DATE]
#                          [PASS_REGULAR_EXPRESSION <regex>] [TIMEOUT <seconds>])
#
# The test runs tests/repo_check/drivers/r6-269-tool-check.cmake in script mode: the driver starts TOOL with TOOL_ARGS
# in the source folder, saves its standard output and error, then runs `mg_repo_check <subcommand> --root <source dir>
# <args> --raw <stdout> --tool-exit <code> --tool-stderr <stderr> --elapsed-s <seconds>`; mg_repo_check itself starts no
# process. The registration joins MG_REPO_CHECK_REGISTRATIONS like mg_add_repo_check, so the batch parity check sees
# it. Kept separate from MidiGenesisRepoCheck.cmake so the test lists that need it (tests/qt, tests/pianoroll.cmake,
# included before tests/repo_check) can include it without depending on include order. Portable: no cmd or powershell.
include_guard(GLOBAL)

find_package(Git QUIET)

function(mg_add_repo_tool_check)
    cmake_parse_arguments(RT "ADD_REVISION;ADD_DATE" "NAME;CHECK;TOOL;PASS_REGULAR_EXPRESSION;TIMEOUT" "TOOL_ARGS;ARGS" ${ARGN})
    if(NOT RT_NAME OR NOT RT_CHECK OR NOT RT_TOOL)
        message(FATAL_ERROR "mg_add_repo_tool_check: NAME, CHECK and TOOL are required")
    endif()
    if(RT_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "mg_add_repo_tool_check(${RT_NAME}): unknown arguments ${RT_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT TARGET mg_repo_check)
        message(FATAL_ERROR "mg_add_repo_tool_check(${RT_NAME}): target mg_repo_check is not defined (tools/ not added)")
    endif()
    # One value per variable (MG_RC_ARG<i>, MG_RC_TOOL_ARG<i>) so no list separator is ever re-split.
    set(defs "")
    set(i 0)
    foreach(arg IN LISTS RT_ARGS)
        list(APPEND defs "-DMG_RC_ARG${i}=${arg}")
        math(EXPR i "${i} + 1")
    endforeach()
    set(j 0)
    foreach(arg IN LISTS RT_TOOL_ARGS)
        list(APPEND defs "-DMG_RC_TOOL_ARG${j}=${arg}")
        math(EXPR j "${j} + 1")
    endforeach()
    if(RT_ADD_REVISION)
        list(APPEND defs "-DMG_RC_ADD_REVISION=ON" "-DMG_RC_GIT=${GIT_EXECUTABLE}")
    endif()
    if(RT_ADD_DATE)
        list(APPEND defs "-DMG_RC_ADD_DATE=ON")
    endif()
    set(timeout 300)
    if(RT_TIMEOUT)
        set(timeout ${RT_TIMEOUT})
    endif()
    add_test(NAME ${RT_NAME}
        COMMAND ${CMAKE_COMMAND}
            "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
            "-DMG_RC_CHECK=${RT_CHECK}"
            "-DMG_RC_ROOT=${PROJECT_SOURCE_DIR}"
            "-DMG_RC_TOOL=${RT_TOOL}"
            "-DMG_RC_WORK=${CMAKE_BINARY_DIR}/repo_check/${RT_NAME}"
            "-DMG_RC_TIMEOUT=${timeout}"
            "-DMG_RC_ARGC=${i}"
            "-DMG_RC_TOOL_ARGC=${j}"
            ${defs}
            -P "${PROJECT_SOURCE_DIR}/tests/repo_check/drivers/r6-269-tool-check.cmake")
    set_tests_properties(${RT_NAME} PROPERTIES TIMEOUT ${timeout})
    if(DEFINED RT_PASS_REGULAR_EXPRESSION AND NOT RT_PASS_REGULAR_EXPRESSION STREQUAL "")
        set_tests_properties(${RT_NAME} PROPERTIES PASS_REGULAR_EXPRESSION "${RT_PASS_REGULAR_EXPRESSION}")
    endif()
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${RT_NAME}\t${RT_CHECK}")
endfunction()
