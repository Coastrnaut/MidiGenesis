# MG-639: the Qt code-generation scanner behind the test-runner guard (cmake -P; no compiler, no Qt).
#   cmake -DFIXTURES=<tests/fixtures/autogen_guard> -P autogen_guard_test.cmake
# A Qt test program without AUTOMOC whose sources need moc/uic makes mg_finalize_test_runners() fail; this checks the
# scanner's verdict per fixture source (and its same-name header).
cmake_minimum_required(VERSION 3.25)
function(_mg_fail msg)
    message(SEND_ERROR "${msg}")
    set_property(GLOBAL APPEND PROPERTY MG_BUILD_TEST_FAILURES "${msg}")
endfunction()
if(NOT FIXTURES)
    message(FATAL_ERROR "pass -DFIXTURES=<dir>")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/MidiGenesisTestRunners.cmake")
if(NOT COMMAND mg_sources_need_autogen)
    message(FATAL_ERROR "autogen_guard: mg_sources_need_autogen is not defined")
endif()

function(expect_need expected)
    mg_sources_need_autogen(need where "${FIXTURES}" ${ARGN})
    if((expected AND NOT need) OR (NOT expected AND need))
        _mg_fail("autogen_guard: ${ARGN}: expected ${expected}, got '${need}' (${where})")
    else()
        message(STATUS "autogen_guard: ${ARGN} -> ${need} ${where}")
    endif()
endfunction()

expect_need(FALSE plain.cpp)
expect_need(FALSE comment_only.cpp)
expect_need(FALSE plain.cpp comment_only.cpp)
expect_need(TRUE qobject.cpp)
expect_need(TRUE gadget_header.cpp)
expect_need(TRUE moc_include.cpp)
expect_need(TRUE ui_include.cpp)
expect_need(TRUE namespace.cpp)
expect_need(TRUE plain.cpp qobject.cpp)
# Absolute paths and generator expressions: absolute is scanned, a generator expression is skipped (not a file).
expect_need(TRUE "${FIXTURES}/qobject.cpp")
expect_need(FALSE "$<$<CONFIG:Debug>:qobject.cpp>")
# A missing file is not a hit (the build reports missing sources itself).
expect_need(FALSE does_not_exist.cpp)

# The reported location names the file that needs generation.
mg_sources_need_autogen(need where "${FIXTURES}" plain.cpp gadget_header.cpp)
if(NOT where MATCHES "gadget_header\.h$")
    _mg_fail("autogen_guard: expected the same-name header as location, got '${where}'")
endif()
get_property(failures GLOBAL PROPERTY MG_BUILD_TEST_FAILURES)
list(LENGTH failures n)
if(n GREATER 0)
    message(FATAL_ERROR "autogen_guard: ${n} failure(s)")
endif()
message(STATUS "autogen_guard: OK")
