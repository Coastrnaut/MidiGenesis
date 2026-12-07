# mg_windows_only_tests (MG-992, Round 7 L4): marks tests whose checks exist only on Windows.
#
#   mg_windows_only_tests(REASON <text> TESTS <test name> ...)
#
# On every platform each named test that is registered gets the CTest label `windows_only` and the test property
# MG_SKIP_REASON=<text> (shown by `ctest --show-only=json-v1`). Off Windows the test is also DISABLED, so CTest reports it
# "Not Run (Disabled)" (never passed, never failed). On Windows nothing else changes: command, pass condition, timeout,
# serial flag and working directory stay as registered. Every name is written to <build>/windows_only/registry.tsv as
# `<name>\t<reason>\t<present>` (present 1 when the test is registered in this configuration, 0 otherwise) for
# governance.r7_windows_only_labels. Product portability defects are never hidden here: only tests whose subject is a
# Windows-only facility are listed (tests/windows_only.cmake).
include_guard(GLOBAL)

set(MG_WINDOWS_ONLY_REGISTRY "${CMAKE_BINARY_DIR}/windows_only/registry.tsv")

function(mg_windows_only_registry_reset)
    file(WRITE "${MG_WINDOWS_ONLY_REGISTRY}" "")
endfunction()

function(mg_windows_only_tests)
    cmake_parse_arguments(WO "" "REASON" "TESTS" ${ARGN})
    if(WO_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "mg_windows_only_tests: unknown arguments ${WO_UNPARSED_ARGUMENTS}")
    endif()
    string(STRIP "${WO_REASON}" _reason)
    string(LENGTH "${_reason}" _len)
    if(_len LESS 10)
        message(FATAL_ERROR "mg_windows_only_tests: REASON must name the Windows-only facility (at least 10 characters)")
    endif()
    if(_reason MATCHES "[\t\n]")
        message(FATAL_ERROR "mg_windows_only_tests: REASON must be one line without tabs (a semicolon splits it and is refused as an unknown argument)")
    endif()
    if(NOT WO_TESTS)
        message(FATAL_ERROR "mg_windows_only_tests: TESTS is required")
    endif()
    foreach(_t IN LISTS WO_TESTS)
        if(TEST "${_t}")
            set_property(TEST "${_t}" APPEND PROPERTY LABELS windows_only)
            set_property(TEST "${_t}" PROPERTY MG_SKIP_REASON "${_reason}")
            if(NOT WIN32)
                set_property(TEST "${_t}" PROPERTY DISABLED TRUE)
            endif()
            set(_present 1)
        else()
            set(_present 0)
        endif()
        file(APPEND "${MG_WINDOWS_ONLY_REGISTRY}" "${_t}\t${_reason}\t${_present}\n")
    endforeach()
endfunction()
