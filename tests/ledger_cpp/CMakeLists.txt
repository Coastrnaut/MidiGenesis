# MG-837 (R6-261): mg_ledger round trip, validate differential and harness negative tests (cmake -P drivers).
# Included from tests/CMakeLists.txt. The two tests that run ledger.py need Python; all three read git history
# (the historical ledgers and the planted stale-evidence cases; CI clones with fetch-depth 0).
include("${PROJECT_SOURCE_DIR}/cmake/MidiGenesisLedger.cmake")
set(_mg_ledger_dir "${CMAKE_CURRENT_LIST_DIR}")

add_test(NAME governance.r6_ledger_cpp_roundtrip
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/roundtrip"
            "-DPYTHON=${Python3_EXECUTABLE}" -P "${_mg_ledger_dir}/roundtrip.cmake")
set_tests_properties(governance.r6_ledger_cpp_roundtrip PROPERTIES TIMEOUT 300 LABELS "governance;ledger_cpp")

if(Python3_EXECUTABLE)
    file(GLOB _mg_ledger_cases CONFIGURE_DEPENDS "${_mg_ledger_dir}/cases/validate/[0-9]*.cmake")
    list(SORT _mg_ledger_cases)
    mg_ledger_diff_command(_mg_ledger_validate_cmd NAME validate_diff COMMAND validate CASES ${_mg_ledger_cases}
        REPORT "${CMAKE_BINARY_DIR}/ledger_cpp/validate_diff-report.md")
    add_test(NAME governance.r6_ledger_cpp_validate_diff COMMAND ${_mg_ledger_validate_cmd})
    set_tests_properties(governance.r6_ledger_cpp_validate_diff PROPERTIES TIMEOUT 600 LABELS "governance;ledger_cpp")

    add_test(NAME governance.r6_ledger_cpp_negative
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DPYTHON=${Python3_EXECUTABLE}"
                "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/negative"
                -P "${_mg_ledger_dir}/negative.cmake")
    set_tests_properties(governance.r6_ledger_cpp_negative PROPERTIES TIMEOUT 300 LABELS "governance;ledger_cpp")

    # MG-838 (R6-262): record (with extend), set (with wording) and lint differentials; every case sets its own
    # arguments (CASE_ARGS). Write commands run on platform-newline copies with one fixed clock for both tools.
    set(_mg_ledger_now "2026-12-04T12:00:00+00:00")
    file(GLOB _mg_ledger_record_cases CONFIGURE_DEPENDS "${_mg_ledger_dir}/cases/record/[0-9]*.cmake")
    list(SORT _mg_ledger_record_cases)
    mg_ledger_diff_command(_mg_ledger_record_cmd NAME record_diff COMMAND record CASES ${_mg_ledger_record_cases}
        NATIVE_EOL WRITES FIXED_NOW "${_mg_ledger_now}" REPORT "${CMAKE_BINARY_DIR}/ledger_cpp/record_diff-report.md")
    add_test(NAME governance.r6_ledger_cpp_record_diff COMMAND ${_mg_ledger_record_cmd})
    set_tests_properties(governance.r6_ledger_cpp_record_diff PROPERTIES TIMEOUT 900 LABELS "governance;ledger_cpp")

    file(GLOB _mg_ledger_set_cases CONFIGURE_DEPENDS "${_mg_ledger_dir}/cases/set/[0-9]*.cmake")
    list(SORT _mg_ledger_set_cases)
    mg_ledger_diff_command(_mg_ledger_set_cmd NAME set_diff COMMAND set CASES ${_mg_ledger_set_cases}
        NATIVE_EOL WRITES FIXED_NOW "${_mg_ledger_now}" REPORT "${CMAKE_BINARY_DIR}/ledger_cpp/set_diff-report.md")
    add_test(NAME governance.r6_ledger_cpp_set_diff COMMAND ${_mg_ledger_set_cmd})
    set_tests_properties(governance.r6_ledger_cpp_set_diff PROPERTIES TIMEOUT 900 LABELS "governance;ledger_cpp")

    file(GLOB _mg_ledger_lint_cases CONFIGURE_DEPENDS "${_mg_ledger_dir}/cases/lint/[0-9]*.cmake")
    list(SORT _mg_ledger_lint_cases)
    mg_ledger_diff_command(_mg_ledger_lint_cmd NAME lint_diff COMMAND lint CASES ${_mg_ledger_lint_cases}
        FIXED_NOW "${_mg_ledger_now}" REPORT "${CMAKE_BINARY_DIR}/ledger_cpp/lint_diff-report.md")
    add_test(NAME governance.r6_ledger_cpp_lint_diff COMMAND ${_mg_ledger_lint_cmd})
    set_tests_properties(governance.r6_ledger_cpp_lint_diff PROPERTIES TIMEOUT 900 LABELS "governance;ledger_cpp")
endif()
