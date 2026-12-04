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
endif()
