# mg_add_repo_check: register a repository check of the mg_repo_check program under a CTest name (MG-836).
#
#   mg_add_repo_check(NAME <ctest name> CHECK <subcommand> [ARGS <arg> ...] [WILL_FAIL] [FIXTURE <dir>]
#                     [PASS_REGULAR_EXPRESSION <regex>] [SKIP_RETURN_CODE <n>])
#
# The test runs cmake/RepoCheckDriver.cmake in script mode. Without FIXTURE the driver writes the repository file
# list with `git ls-files` (when git was found) and runs `mg_repo_check <subcommand> --root <source dir> --files
# <list> <args>`; with FIXTURE the check runs on that folder as its root without a file list. A non-zero exit of the
# program fails the test; with SKIP_RETURN_CODE <n> (MG-1142: 77, passed through by the driver) that exit is a CTest
# skip (Not Run), never a pass. Every registration is also written to <build>/repo_check/registrations.txt
# (`<name>\t<subcommand>` per line) at the end of configure, for `mg_repo_check batch-parity` (by hand; no CTest).
# Portable: no cmd, powershell or Windows-only CMake commands.
include_guard(GLOBAL)

find_package(Git QUIET)

function(mg_add_repo_check)
    cmake_parse_arguments(RC "WILL_FAIL" "NAME;CHECK;FIXTURE;PASS_REGULAR_EXPRESSION;SKIP_RETURN_CODE" "ARGS" ${ARGN})
    if(NOT RC_NAME OR NOT RC_CHECK)
        message(FATAL_ERROR "mg_add_repo_check: NAME and CHECK are required")
    endif()
    if(RC_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "mg_add_repo_check(${RC_NAME}): unknown arguments ${RC_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT TARGET mg_repo_check)
        message(FATAL_ERROR "mg_add_repo_check(${RC_NAME}): target mg_repo_check is not defined (tools/ not added)")
    endif()
    set(root "${PROJECT_SOURCE_DIR}")
    set(list_file "")
    if(RC_FIXTURE)
        set(root "${RC_FIXTURE}")
    elseif(GIT_EXECUTABLE)
        set(list_file "${CMAKE_BINARY_DIR}/repo_check/${RC_NAME}.files")
    endif()
    # Arguments travel one per variable (MG_RC_ARGC, MG_RC_ARG0..N) so no list separator is ever re-split.
    set(arg_defs "")
    set(i 0)
    foreach(arg IN LISTS RC_ARGS)
        list(APPEND arg_defs "-DMG_RC_ARG${i}=${arg}")
        math(EXPR i "${i} + 1")
    endforeach()
    set(_cmd ${CMAKE_COMMAND}
            "-DMG_RC_EXE=$<TARGET_FILE:mg_repo_check>"
            "-DMG_RC_CHECK=${RC_CHECK}"
            "-DMG_RC_ROOT=${root}"
            "-DMG_RC_LIST=${list_file}"
            "-DMG_RC_GIT=${GIT_EXECUTABLE}"
            "-DMG_RC_ARGC=${i}"
            ${arg_defs}
            -P "${PROJECT_SOURCE_DIR}/cmake/RepoCheckDriver.cmake")
    # MG-1199: a temp_leak subject runs through the stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
    if(COMMAND mg_test_stamp_command)
        mg_test_stamp_command(${RC_NAME} _cmd ${_cmd})
    endif()
    add_test(NAME ${RC_NAME} COMMAND ${_cmd})
    set_tests_properties(${RC_NAME} PROPERTIES TIMEOUT 300)
    if(RC_WILL_FAIL)
        set_tests_properties(${RC_NAME} PROPERTIES WILL_FAIL TRUE)
    endif()
    if(DEFINED RC_PASS_REGULAR_EXPRESSION AND NOT RC_PASS_REGULAR_EXPRESSION STREQUAL "")
        set_tests_properties(${RC_NAME} PROPERTIES PASS_REGULAR_EXPRESSION "${RC_PASS_REGULAR_EXPRESSION}")
    endif()
    if(DEFINED RC_SKIP_RETURN_CODE AND NOT RC_SKIP_RETURN_CODE STREQUAL "")
        set_tests_properties(${RC_NAME} PROPERTIES SKIP_RETURN_CODE "${RC_SKIP_RETURN_CODE}")
    endif()
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${RC_NAME}\t${RC_CHECK}")
endfunction()

function(_mg_repo_check_write_registrations)
    get_property(regs GLOBAL PROPERTY MG_REPO_CHECK_REGISTRATIONS)
    set(text "")
    foreach(r IN LISTS regs)
        string(APPEND text "${r}\n")
    endforeach()
    file(WRITE "${CMAKE_BINARY_DIR}/repo_check/registrations.txt" "${text}")
endfunction()

# Written once, after every list file of the build has been read.
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _mg_repo_check_write_registrations)
