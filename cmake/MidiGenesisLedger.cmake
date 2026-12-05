# mg_ledger expected-output harness registration (MG-837, R6-261; MG-870). The harness is
# tests/ledger_cpp/ledger_cases.cmake (cmake -P): every case runs one mg_ledger command on a scratch copy of the pinned
# ledger and compares a fingerprint of the run with its fixture under tests/ledger_cpp/expected/<set>/<case>.txt.
# CTest commands are built with mg_ledger_cases_command() and registered with a literal
# `add_test(NAME <name> COMMAND ${var})` so the static test-name readers still see the name.
# Portable rule (owner 2026-12-04): CMake and CTest only; no command shells or Windows-only commands.
set(MG_LEDGER_CASES_SCRIPT "${PROJECT_SOURCE_DIR}/tests/ledger_cpp/ledger_cases.cmake")
set(MG_LEDGER_ROUNDTRIP_SCRIPT "${PROJECT_SOURCE_DIR}/tests/ledger_cpp/roundtrip.cmake")
set(MG_LEDGER_CASES_DIR "${PROJECT_SOURCE_DIR}/tests/ledger_cpp/cases")
set(MG_LEDGER_EXPECTED_DIR "${PROJECT_SOURCE_DIR}/tests/ledger_cpp/expected")
# The commit whose ledger every case starts from: the fixtures were recorded on it (parity record in
# specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md). Later ledger records never change a fixture.
# Reading it needs full git history (CI clones with fetch-depth 0).
set(MG_LEDGER_FIXTURE_REV "1dd303820b9d7cb479b4c62d5561e53168aedaf9")

# mg_ledger_cases_command(<out-var> NAME <scratch-name> CASES <case files...> [REPORT <file>])
# Sets <out-var> to the `cmake -P` command line that runs the cases (from any set folder under cases/) against their
# fixtures. The run options (platform newlines, writes, fixed clock) follow each case's set folder.
function(mg_ledger_cases_command out)
    cmake_parse_arguments(PARSE_ARGV 1 A "" "NAME;REPORT" "CASES")
    if(NOT A_NAME OR NOT A_CASES)
        message(FATAL_ERROR "mg_ledger_cases_command: NAME and CASES are required")
    endif()
    list(JOIN A_CASES "|" _cases)
    set(_c "${CMAKE_COMMAND}"
        "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
        "-DREPO=${PROJECT_SOURCE_DIR}"
        "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/${A_NAME}"
        "-DEXPECTED=${MG_LEDGER_EXPECTED_DIR}"
        "-DLEDGER_REV=${MG_LEDGER_FIXTURE_REV}"
        "-DCASES=${_cases}")
    if(A_REPORT)
        list(APPEND _c "-DREPORT=${A_REPORT}")
    endif()
    list(APPEND _c -P "${MG_LEDGER_CASES_SCRIPT}")
    set(${out} "${_c}" PARENT_SCOPE)
endfunction()

# mg_ledger_case_files(<out-var> <set> [<case number prefixes...>]): the sorted case files of one set folder; with
# prefixes (e.g. 01 02 34) only the cases whose file name starts with one of them.
function(mg_ledger_case_files out set)
    file(GLOB _all CONFIGURE_DEPENDS "${MG_LEDGER_CASES_DIR}/${set}/[0-9]*.cmake")
    list(SORT _all)
    if(ARGC LESS 3)
        set(${out} "${_all}" PARENT_SCOPE)
        return()
    endif()
    set(_sel "")
    foreach(_f IN LISTS _all)
        get_filename_component(_n "${_f}" NAME)
        foreach(_p IN LISTS ARGN)
            if(_n MATCHES "^${_p}-")
                list(APPEND _sel "${_f}")
            endif()
        endforeach()
    endforeach()
    list(LENGTH ARGN _want)
    list(LENGTH _sel _got)
    if(NOT _want EQUAL _got)
        message(FATAL_ERROR "mg_ledger_case_files: ${set}: ${_got} of ${_want} cases found (${ARGN})")
    endif()
    set(${out} "${_sel}" PARENT_SCOPE)
endfunction()
