# mg_ledger differential harness registration (MG-837, R6-261). The harness itself is tests/ledger_cpp/ledger_diff.cmake
# (cmake -P); later mg_ledger features (R6-262..) build their CTest commands with mg_ledger_diff_command() and register
# them with a literal `add_test(NAME <name> COMMAND ${var})` so the static test-name readers still see the name.
# Portable rule (owner 2026-12-04): CMake and CTest only; no command shells or Windows-only commands.
set(MG_LEDGER_DIFF_SCRIPT "${PROJECT_SOURCE_DIR}/tests/ledger_cpp/ledger_diff.cmake")
set(MG_LEDGER_ROUNDTRIP_SCRIPT "${PROJECT_SOURCE_DIR}/tests/ledger_cpp/roundtrip.cmake")
set(MG_LEDGER_CASES_DIR "${PROJECT_SOURCE_DIR}/tests/ledger_cpp/cases")

# mg_ledger_diff_command(<out-var> NAME <scratch-name> COMMAND <ledger args...> [CASES <case files...>]
#                        [REPORT <file>] [NATIVE_EOL] [WRITES] [FIXED_NOW <time>])
# Sets <out-var> to the `cmake -P` command line that runs <ledger args...> with `python -I scripts/ledger.py` and with
# mg_ledger on separate scratch copies of every case and compares exit codes, stdout and the ledger files.
function(mg_ledger_diff_command out)
    cmake_parse_arguments(PARSE_ARGV 1 A "NATIVE_EOL;WRITES" "NAME;REPORT;FIXED_NOW" "COMMAND;CASES")
    if(NOT A_NAME OR NOT A_COMMAND)
        message(FATAL_ERROR "mg_ledger_diff_command: NAME and COMMAND are required")
    endif()
    list(JOIN A_COMMAND "|" _cmd)
    list(JOIN A_CASES "|" _cases)
    set(_c "${CMAKE_COMMAND}"
        "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
        "-DPYTHON=${Python3_EXECUTABLE}"
        "-DREPO=${PROJECT_SOURCE_DIR}"
        "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/${A_NAME}"
        "-DCOMMAND=${_cmd}"
        "-DCASES=${_cases}")
    if(A_REPORT)
        list(APPEND _c "-DREPORT=${A_REPORT}")
    endif()
    if(A_NATIVE_EOL)
        list(APPEND _c "-DNATIVE_EOL=ON")
    endif()
    if(A_WRITES)
        list(APPEND _c "-DWRITES=ON")
    endif()
    if(A_FIXED_NOW)
        list(APPEND _c "-DFIXED_NOW=${A_FIXED_NOW}")
    endif()
    list(APPEND _c -P "${MG_LEDGER_DIFF_SCRIPT}")
    set(${out} "${_c}" PARENT_SCOPE)
endfunction()
