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

# MG-839 (R6-263): generated pages, baseline integrity and CI run evidence on mg_ledger. The first five names are the
# existing governance checks (moved here from tests/governance/CMakeLists.txt with their names unchanged; the Python
# harnesses tests/scripts/test_baseline_check.py and test_ci_evidence.py became the cmake -P drivers below). They need
# no Python. governance.r6_ledger_cpp_evidence_diff compares the pages with the Python generators byte for byte.
add_test(NAME governance.owner_review COMMAND mg_ledger --root "${PROJECT_SOURCE_DIR}" owner-review --check)
set_tests_properties(governance.owner_review PROPERTIES PASS_REGULAR_EXPRESSION "owner review up to date" TIMEOUT 120
    LABELS "governance;ledger_cpp")
add_test(NAME governance.baseline_integrity COMMAND mg_ledger --root "${PROJECT_SOURCE_DIR}" baseline check)
set_tests_properties(governance.baseline_integrity PROPERTIES
    PASS_REGULAR_EXPRESSION "136/136 historical records unchanged; evidence [0-9]+ checked, 0 missing, 0 mismatched"
    TIMEOUT 300 LABELS "governance;ledger_cpp")
add_test(NAME governance.baseline_report COMMAND mg_ledger --root "${PROJECT_SOURCE_DIR}" baseline report --check-stale)
set_tests_properties(governance.baseline_report PROPERTIES PASS_REGULAR_EXPRESSION "reconciliation report current"
    TIMEOUT 120 LABELS "governance;ledger_cpp")
add_test(NAME governance.baseline_negative
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/baseline_negative" -P "${_mg_ledger_dir}/baseline_negative.cmake")
set_tests_properties(governance.baseline_negative PROPERTIES PASS_REGULAR_EXPRESSION "baseline_negative.cmake: all cases ok"
    TIMEOUT 600 LABELS "governance;ledger_cpp" RESOURCE_LOCK mg_autonomy_evidence)
add_test(NAME governance.ci_evidence
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/ci_evidence" -P "${_mg_ledger_dir}/ci_evidence.cmake")
set_tests_properties(governance.ci_evidence PROPERTIES PASS_REGULAR_EXPRESSION "ci_evidence.cmake: all cases ok"
    TIMEOUT 120 LABELS "governance;ledger_cpp")
if(Python3_EXECUTABLE)
    file(GLOB _mg_ledger_report_cases CONFIGURE_DEPENDS "${_mg_ledger_dir}/cases/reports/[0-9]*.cmake")
    list(SORT _mg_ledger_report_cases)
    list(JOIN _mg_ledger_report_cases "|" _mg_ledger_report_cases)
    add_test(NAME governance.r6_ledger_cpp_evidence_diff
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DPYTHON=${Python3_EXECUTABLE}"
                "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/evidence_diff"
                "-DCASES=${_mg_ledger_report_cases}" "-DREPORT=${CMAKE_BINARY_DIR}/ledger_cpp/evidence_diff-report.md"
                -P "${_mg_ledger_dir}/reports_diff.cmake")
    set_tests_properties(governance.r6_ledger_cpp_evidence_diff PROPERTIES
        PASS_REGULAR_EXPRESSION "reports_diff.cmake: all cases SAME" TIMEOUT 900 LABELS "governance;ledger_cpp")
endif()
