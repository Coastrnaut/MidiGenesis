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

# MG-839 (R6-263): generated pages, baseline integrity and CI run evidence on mg_ledger. The first five names are the
# existing governance checks (moved here from tests/governance/CMakeLists.txt with their names unchanged; the Python
# harnesses tests/scripts/test_baseline_check.py and test_ci_evidence.py became the cmake -P drivers below). They need
# no Python. governance.r6_ledger_cpp_evidence_diff compares the pages with the Python generators byte for byte.
add_test(NAME governance.owner_review COMMAND mg_ledger --root "${PROJECT_SOURCE_DIR}" owner-review --check)
set_tests_properties(governance.owner_review PROPERTIES PASS_REGULAR_EXPRESSION "owner review up to date" TIMEOUT 120
    LABELS "governance;ledger_cpp")
add_test(NAME governance.baseline_integrity COMMAND mg_ledger --root "${PROJECT_SOURCE_DIR}" baseline check)
set_tests_properties(governance.baseline_integrity PROPERTIES
    PASS_REGULAR_EXPRESSION "136/136 historical records unchanged; evidence [0-9]+ checked, [0-9]+ not available locally, 0 mismatched"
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

# MG-840 (R6-264): `mg_ledger bind` against scripts/speckit_feature.py on scratch roots (ledger hit, plan fallback with
# both heading separators, unknown id, started.json first-bind rules). Without Python only the mg_ledger verdicts run.
add_test(NAME governance.r6_ledger_cpp_bind_diff
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DPYTHON=${Python3_EXECUTABLE}"
            "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/bind_diff"
            -P "${_mg_ledger_dir}/bind_diff.cmake")
set_tests_properties(governance.r6_ledger_cpp_bind_diff PROPERTIES PASS_REGULAR_EXPRESSION "bind_diff.cmake: all cases ok"
    TIMEOUT 600 LABELS "governance;ledger_cpp")
