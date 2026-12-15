# MG-837 (R6-261), MG-838 (R6-262), MG-870: mg_ledger round trip, the fixed expected-output case sets and the harness
# negative test (cmake -P drivers). Included from tests/CMakeLists.txt. No Python: the differential side against the
# retired scripts/ledger.py ended with MG-870 (parity record in specs/870-*/parity.md). The case sets read the pinned
# ledger and the planted stale-evidence cases from git history (CI clones with fetch-depth 0).
include("${PROJECT_SOURCE_DIR}/cmake/MidiGenesisLedger.cmake")
set(_mg_ledger_dir "${CMAKE_CURRENT_LIST_DIR}")
set(_mg_ledger_pass "ledger_cases.cmake: all [0-9]+ cases match")

# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(governance.r6_ledger_cpp_roundtrip _mg_stamped_cmd ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/roundtrip" -P "${_mg_ledger_dir}/roundtrip.cmake")
add_test(NAME governance.r6_ledger_cpp_roundtrip COMMAND ${_mg_stamped_cmd})
set_tests_properties(governance.r6_ledger_cpp_roundtrip PROPERTIES TIMEOUT 300 LABELS "governance;ledger_cpp")

add_test(NAME governance.r6_ledger_cpp_negative
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/negative" "-DLEDGER_REV=${MG_LEDGER_FIXTURE_REV}"
            -P "${_mg_ledger_dir}/negative.cmake")
set_tests_properties(governance.r6_ledger_cpp_negative PROPERTIES TIMEOUT 300 LABELS "governance;ledger_cpp"
    PASS_REGULAR_EXPRESSION "negative.cmake: all negative checks behave")

# One test per case set; every case sets its own arguments (CASE_ARGS) or runs `validate`.
foreach(_set validate record set lint)
    mg_ledger_case_files(_mg_ledger_${_set}_cases ${_set})
    mg_ledger_cases_command(_mg_ledger_${_set}_cmd NAME ${_set}_diff CASES ${_mg_ledger_${_set}_cases}
        REPORT "${CMAKE_BINARY_DIR}/ledger_cpp/${_set}_diff-report.md")
endforeach()
add_test(NAME governance.r6_ledger_cpp_validate_diff COMMAND ${_mg_ledger_validate_cmd})
add_test(NAME governance.r6_ledger_cpp_record_diff COMMAND ${_mg_ledger_record_cmd})
add_test(NAME governance.r6_ledger_cpp_set_diff COMMAND ${_mg_ledger_set_cmd})
add_test(NAME governance.r6_ledger_cpp_lint_diff COMMAND ${_mg_ledger_lint_cmd})
set_tests_properties(governance.r6_ledger_cpp_validate_diff governance.r6_ledger_cpp_record_diff
    governance.r6_ledger_cpp_set_diff governance.r6_ledger_cpp_lint_diff PROPERTIES
    PASS_REGULAR_EXPRESSION "${_mg_ledger_pass}" TIMEOUT 600 LABELS "governance;ledger_cpp")

# MG-870: current, real and summary (the last ledger.py-only commands) and record's --tests/--replace paths.
mg_ledger_case_files(_mg_ledger_commands_cases commands)
mg_ledger_cases_command(_mg_ledger_commands_cmd NAME commands CASES ${_mg_ledger_commands_cases}
    REPORT "${CMAKE_BINARY_DIR}/ledger_cpp/commands-report.md")
add_test(NAME governance.r6_mg_ledger_commands COMMAND ${_mg_ledger_commands_cmd})
set_tests_properties(governance.r6_mg_ledger_commands PROPERTIES PASS_REGULAR_EXPRESSION "${_mg_ledger_pass}"
    TIMEOUT 600 LABELS "governance;ledger_cpp")

# MG-870: the seven Python harness names keep their names and run the matching cases of the fixed case sets
# (tests/scripts/test_ledger.py, test_ledger_wording.py, test_round2_audit.py, test_ledger_extend.py,
# test_ledger_extend_round5.py, test_ledger_extend_round6.py and test_round6_amend_sequence.py are deleted; coverage
# map in specs/870-*/parity.md).
mg_ledger_case_files(_v validate 01 02 03 04 05 06 07 08 09 10 11 34 35 36)
mg_ledger_case_files(_s set 03 05 06)
mg_ledger_case_files(_c commands 03 09)
mg_ledger_cases_command(_mg_ledger_validator_cmd NAME ledger_validator CASES ${_v} ${_s} ${_c})
add_test(NAME governance.ledger_validator COMMAND ${_mg_ledger_validator_cmd})
mg_ledger_case_files(_s set 10 11 12 13 14 15)
mg_ledger_case_files(_v validate 28 29 30 31 39)
mg_ledger_cases_command(_mg_ledger_wording_cmd NAME ledger_wording CASES ${_s} ${_v})
add_test(NAME governance.ledger_wording COMMAND ${_mg_ledger_wording_cmd})
mg_ledger_case_files(_v validate 00 15 16 17 18 19 20 21 22 23 24 25 26 27)
mg_ledger_cases_command(_mg_ledger_audit_cmd NAME round2_audit CASES ${_v})
add_test(NAME governance.round2_audit COMMAND ${_mg_ledger_audit_cmd})
mg_ledger_case_files(_e extend 01 02 03 04 05 06 07 08 09 10 11)
mg_ledger_case_files(_r record 10 11 12 13 14 15 16 17 18 19 20)
mg_ledger_cases_command(_mg_ledger_extend_cmd NAME ledger_extend_negative CASES ${_e} ${_r})
add_test(NAME governance.ledger_extend_negative COMMAND ${_mg_ledger_extend_cmd})
mg_ledger_case_files(_e extend 21 22 23 24 25 26 27 28 29)
mg_ledger_cases_command(_mg_ledger_extend5_cmd NAME ledger_extend_round5_negative CASES ${_e})
add_test(NAME governance.ledger_extend_round5_negative COMMAND ${_mg_ledger_extend5_cmd})
mg_ledger_case_files(_e extend 41 42 43)
mg_ledger_cases_command(_mg_ledger_extend6_cmd NAME ledger_extend_round6 CASES ${_e})
add_test(NAME governance.ledger_extend_round6 COMMAND ${_mg_ledger_extend6_cmd})
mg_ledger_case_files(_e extend 61 62 63 64 65 66 67)
mg_ledger_cases_command(_mg_ledger_amend_cmd NAME round6_amend_sequence CASES ${_e})
add_test(NAME governance.round6_amend_sequence COMMAND ${_mg_ledger_amend_cmd})
set_tests_properties(governance.ledger_validator governance.ledger_wording governance.round2_audit
    governance.ledger_extend_negative governance.ledger_extend_round5_negative governance.ledger_extend_round6
    governance.round6_amend_sequence PROPERTIES PASS_REGULAR_EXPRESSION "${_mg_ledger_pass}" TIMEOUT 600
    LABELS "governance;ledger_cpp")

# Chore 2026-12-08 (test robustness): every case-set test above runs mg_ledger with --root <this checkout> and the
# checkout as working directory, so they all read and rewrite the same git-answer cache file for this checkout in the
# temporary folder (mg-ledger-cpp-git-<hash>.json, tools/ledger/validate.cpp) and several run the same case files
# (governance.ledger_validator repeats validate cases of governance.r6_ledger_cpp_validate_diff). One shared
# RESOURCE_LOCK runs them one at a time with respect to each other only; unlike RUN_SERIAL (about 500 s of serial
# time at gate CG) the rest of the suite keeps running beside them.
set_tests_properties(governance.r6_ledger_cpp_validate_diff governance.r6_ledger_cpp_record_diff
    governance.r6_ledger_cpp_set_diff governance.r6_ledger_cpp_lint_diff governance.r6_mg_ledger_commands
    governance.ledger_validator governance.ledger_wording governance.round2_audit governance.ledger_extend_negative
    governance.ledger_extend_round5_negative governance.ledger_extend_round6 governance.round6_amend_sequence
    PROPERTIES RESOURCE_LOCK mg_ledger_checkout_cases)

# MG-839 (R6-263): generated pages, baseline integrity and CI run evidence on mg_ledger. The first five names are the
# existing governance checks (moved here from tests/governance/CMakeLists.txt with their names unchanged; the Python
# harnesses tests/scripts/test_baseline_check.py and test_ci_evidence.py became the cmake -P drivers below). They need
# no Python. governance.r6_ledger_cpp_evidence_diff compares the pages with recorded fixtures (MG-870).
add_test(NAME governance.owner_review COMMAND mg_ledger --root "${PROJECT_SOURCE_DIR}" owner-review --check)
set_tests_properties(governance.owner_review PROPERTIES PASS_REGULAR_EXPRESSION "owner review up to date" TIMEOUT 120
    LABELS "governance;ledger_cpp")
# CR-19 (living backlog): the generated page tests/resources/generated/engineering/backlog/backlog.md matches the ledger
add_test(NAME governance.backlog_view COMMAND mg_ledger --root "${PROJECT_SOURCE_DIR}" backlog --check)
set_tests_properties(governance.backlog_view PROPERTIES PASS_REGULAR_EXPRESSION "backlog view up to date" TIMEOUT 120
    LABELS "governance;ledger_cpp")
# MG-1143 (CR-08): backlog --recordable reads the start labels (planted roots, then this checkout's label file)
add_test(NAME governance.mg_order_start_labels
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DCASES_DIR=${_mg_ledger_dir}/start_labels"
            "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/start_labels"
            -P "${_mg_ledger_dir}/start_labels.cmake")
set_tests_properties(governance.mg_order_start_labels PROPERTIES PASS_REGULAR_EXPRESSION "start_labels.cmake: all cases ok"
    TIMEOUT 120 LABELS "governance;ledger_cpp")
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
file(GLOB _mg_ledger_report_cases CONFIGURE_DEPENDS "${_mg_ledger_dir}/cases/reports/[0-9]*.cmake")
list(SORT _mg_ledger_report_cases)
list(JOIN _mg_ledger_report_cases "|" _mg_ledger_report_cases)
add_test(NAME governance.r6_ledger_cpp_evidence_diff
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/evidence_diff" "-DEXPECTED=${MG_LEDGER_EXPECTED_DIR}"
            "-DLEDGER_REV=${MG_LEDGER_FIXTURE_REV}" "-DCASES=${_mg_ledger_report_cases}"
            "-DREPORT=${CMAKE_BINARY_DIR}/ledger_cpp/evidence_diff-report.md" -P "${_mg_ledger_dir}/reports_diff.cmake")
set_tests_properties(governance.r6_ledger_cpp_evidence_diff PROPERTIES
    PASS_REGULAR_EXPRESSION "reports_diff.cmake: all cases SAME" TIMEOUT 600 LABELS "governance;ledger_cpp")

# MG-840 (R6-264): `mg_ledger bind` on scratch roots (ledger hit, plan fallback with both heading separators, unknown id,
# started.json first-bind rules). MG-873: compared with recorded fixtures (tests/ledger_cpp/expected/bind/) instead of
# the retired Python binder; Python is passed only as the interpreter of the vendored Spec Kit create step (without it
# the four create-step cases are skipped).
add_test(NAME governance.r6_ledger_cpp_bind_diff
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DPYTHON=${Python3_EXECUTABLE}"
            "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/bind_diff"
            -P "${_mg_ledger_dir}/bind_diff.cmake")
set_tests_properties(governance.r6_ledger_cpp_bind_diff PROPERTIES PASS_REGULAR_EXPRESSION "bind_diff.cmake: all cases ok"
    TIMEOUT 600 LABELS "governance;ledger_cpp")

# Lead chore 2026-12-06: a Spec Kit step that fails to start (Windows 0xC0000142 under load, shown as 127 by Git Bash)
# is started again; a persistent failure ends bind with exit 3 and a message instead of the raw status.
# Chore C9 (2026-12-06): the planted interpreter is a small C++ program built for the tests only (it replaced a
# Windows batch file and its governance.r6_tooling_portable allowlist entry).
add_executable(mg_start_failure_standin "${_mg_ledger_dir}/start_failure_standin.cpp")  # also used by ledger_crash_safety
mg_apply_flags(mg_start_failure_standin)
if(Python3_EXECUTABLE)
    add_test(NAME governance.r6_ledger_cpp_bind_start_failure
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DPYTHON=${Python3_EXECUTABLE}"
                "-DSTANDIN=$<TARGET_FILE:mg_start_failure_standin>"
                "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/bind_start_failure"
                -P "${_mg_ledger_dir}/bind_start_failure.cmake")
    set_tests_properties(governance.r6_ledger_cpp_bind_start_failure PROPERTIES
        PASS_REGULAR_EXPRESSION "bind_start_failure.cmake: all cases ok" TIMEOUT 300 LABELS "governance;ledger_cpp")
endif()

# MG-987 (Round 7 L2): tools/ledger has no _WIN32, Windows SDK header or direct C runtime pipe call (the platform seam answers);
# planted self-test included.
add_test(NAME ledger_cpp.r7_portable
    COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/r7_portable"
            -P "${_mg_ledger_dir}/r7_portable.cmake")
set_tests_properties(ledger_cpp.r7_portable PROPERTIES TIMEOUT 120 LABELS "governance;ledger_cpp"
    PASS_REGULAR_EXPRESSION "r7_portable: OK")

# Lead chore 2026-12-09 (four-digit MG ids; owner "Authorize the chore (Recommended)", round8-master-plan.md 12.1
# item 1): planted cases for the shared id form tools/ledger/mgid.h and the plan heading parser (three and four
# digits, MG-999 -> MG-1000, numeric order, MG-1000 vs MG-01000, five digits and non-digits refused, the Round 7
# reservation MG-994..MG-999), and the Round 8 append path end to end on copies of the ledger and plan (manifest, dry
# run with the baseline digest, append, validate, reserved/duplicate/leading-zero/five-digit/gap refusals, record-id
# collisions, evidence rounds table, bind of a four-digit plan entry). The repository ledger is never written.
add_executable(mg_mgid_test "${_mg_ledger_dir}/mgid_test.cpp")
target_link_libraries(mg_mgid_test PRIVATE mg_ledger_lib)
mg_apply_flags(mg_mgid_test)
add_test(NAME governance.r8_mgid_unit
    COMMAND mg_mgid_test "${CMAKE_BINARY_DIR}/ledger_cpp/mgid_unit")
set_tests_properties(governance.r8_mgid_unit PROPERTIES PASS_REGULAR_EXPRESSION "mgid_test: all [0-9]+ cases pass"
    TIMEOUT 120 LABELS "governance;ledger_cpp")
# MG-1001 (R8F01-AC01/AC05/AC06, research QA items 1-3): ledger roundtrip, stale writes, status accounting and later-id
# ordering, each on copies under the build tree (the repository ledger is never written); CR-19 adds ledger_backlog
# (mg_ledger backlog and allocate, planning/backlog.cmake)
foreach(_lt "ledger_roundtrip;roundtrip_old" "ledger_stale;stale" "status_accounting;status_accounting"
        "later_id_ordering;later_id" "ledger_backlog;backlog")
    list(GET _lt 0 _lt_test)
    list(GET _lt 1 _lt_driver)
    add_test(NAME governance.r8_${_lt_test}
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/r8_${_lt_test}" -P "${_mg_ledger_dir}/planning/${_lt_driver}.cmake")
    set_tests_properties(governance.r8_${_lt_test} PROPERTIES
        PASS_REGULAR_EXPRESSION "${_lt_driver}.cmake: all [0-9]+ cases ok" TIMEOUT 1800 LABELS "governance;ledger_cpp")
endforeach()
# Batch ledger edits chore (docs/lab/engineering/rounds/closed-notes.md): allocate --from-tsv, amend-acceptance
# and note --from-tsv on copies under the build tree
add_test(NAME governance.ledger_batch
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/ledger_batch" -P "${_mg_ledger_dir}/planning/batch.cmake")
set_tests_properties(governance.ledger_batch PROPERTIES
    PASS_REGULAR_EXPRESSION "batch.cmake: all [0-9]+ cases ok" TIMEOUT 1800 LABELS "governance;ledger_cpp")
# MG-1003 (R8F02-AC01 citation, AC02 squash, AC03 shallow, AC05 missing): reachable spec history on disposable
# repositories under the build tree (the shallow driver copies the live ledger and reads the live plan, never writes them)
foreach(_sh citation squash shallow missing)
    add_test(NAME governance.r8_spec_history_${_sh}
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DSOURCE_ROOT=${PROJECT_SOURCE_DIR}"
                "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/r8_spec_history_${_sh}"
                -P "${_mg_ledger_dir}/spec_history/${_sh}.cmake")
    set_tests_properties(governance.r8_spec_history_${_sh} PROPERTIES
        PASS_REGULAR_EXPRESSION "${_sh}.cmake: all [0-9]+ cases ok" TIMEOUT 600 LABELS "governance;ledger_cpp")
endforeach()
# MG-1086 (R8F02-AC04 lifecycle, AC06 staged deletion, owner rule refusal): spec-lifecycle on disposable repositories
# under the build tree; the refusal driver also runs apply against the real source tree, which must refuse and leave it
# unchanged (no authorization record exists in this repository)
foreach(_sl merge delete refusal)
    add_test(NAME governance.r8_spec_lifecycle_${_sl}
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DSOURCE_ROOT=${PROJECT_SOURCE_DIR}"
                "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/r8_spec_lifecycle_${_sl}"
                -P "${_mg_ledger_dir}/spec_lifecycle/${_sl}.cmake")
    set_tests_properties(governance.r8_spec_lifecycle_${_sl} PROPERTIES
        PASS_REGULAR_EXPRESSION "${_sl}.cmake: all [0-9]+ cases ok" TIMEOUT 600 LABELS "governance;ledger_cpp")
endforeach()
add_test(NAME governance.r8_ledger_four_digit
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DPYTHON=${Python3_EXECUTABLE}"
            "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/four_digit"
            -P "${_mg_ledger_dir}/four_digit.cmake")
set_tests_properties(governance.r8_ledger_four_digit PROPERTIES PASS_REGULAR_EXPRESSION "four_digit.cmake: all [0-9]+ cases ok"
    TIMEOUT 1800 LABELS "governance;ledger_cpp" RESOURCE_LOCK mg_ledger_checkout_cases)
# MG-3434 (second review): several writers at once, a failed save and planted crashes, on copies under the build tree
add_test(NAME governance.ledger_crash_safety
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/ledger_crash_safety"
            "-DSTANDIN=$<TARGET_FILE:mg_start_failure_standin>" -P "${_mg_ledger_dir}/planning/crash.cmake")
set_tests_properties(governance.ledger_crash_safety PROPERTIES
    PASS_REGULAR_EXPRESSION "crash.cmake: all [0-9]+ cases ok" TIMEOUT 1800 LABELS "governance;ledger_cpp")
# Phase 2 wave 0 (owner decision 97, "### 5. Live ledger"): archived ledger rows, `mg_ledger compact` with its
# before/after comparison, restore/reopen, planted bad stubs and the readers (validate, backlog, views, premerge, lint,
# bind/record/set/wording) on a disposable repository under the build tree; the repository ledger is never read or
# written. Tooling self-test: labelled tooling, not a product guard.
add_test(NAME governance.ledger_archived_rows
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/archived_rows"
            -P "${_mg_ledger_dir}/archive/archive.cmake")
set_tests_properties(governance.ledger_archived_rows PROPERTIES
    PASS_REGULAR_EXPRESSION "archive.cmake: all [0-9]+ cases ok" TIMEOUT 600 LABELS "governance;ledger_cpp;tooling")
