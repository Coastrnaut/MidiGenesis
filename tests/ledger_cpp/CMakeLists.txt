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
# Two short sets of the same cases for the gate (MG-006, MG-134, MG-146); the whole sets above take longer and stay full.
# pass_rules: skipped dependency, pass without checks, mock only, failed check, changed log, mock as a real run, unknown state.
mg_ledger_case_files(_v validate 02 03 04 05 07 09 12)
mg_ledger_cases_command(_mg_ledger_pass_rules_cmd NAME ledger_pass_rules CASES ${_v})
add_test(NAME governance.ledger_pass_rules COMMAND ${_mg_ledger_pass_rules_cmd})
# audit_rules: check not in the manifest, other revision, dirty tree, missing plan, open task, open checklist, open question.
mg_ledger_case_files(_v validate 15 16 17 20 21 22 23)
mg_ledger_cases_command(_mg_ledger_audit_rules_cmd NAME ledger_audit_rules CASES ${_v})
add_test(NAME governance.ledger_audit_rules COMMAND ${_mg_ledger_audit_rules_cmd})
mg_ledger_case_files(_s set 10 11 12 13 14 15)
mg_ledger_case_files(_v validate 28 29 30 31 39)
mg_ledger_cases_command(_mg_ledger_wording_cmd NAME ledger_wording CASES ${_s} ${_v})
mg_ledger_case_files(_v validate 00 15 16 17 18 19 20 21 22 23 24 25 26 27)
mg_ledger_cases_command(_mg_ledger_audit_cmd NAME round2_audit CASES ${_v})
mg_ledger_case_files(_e extend 01 02 03 04 05 06 07 08 09 10 11)
mg_ledger_case_files(_r record 10 11 12 13 14 15 16 17 18 19 20)
mg_ledger_cases_command(_mg_ledger_extend_cmd NAME ledger_extend_negative CASES ${_e} ${_r})
mg_ledger_case_files(_e extend 21 22 23 24 25 26 27 28 29)
mg_ledger_cases_command(_mg_ledger_extend5_cmd NAME ledger_extend_round5_negative CASES ${_e})
mg_ledger_case_files(_e extend 41 42 43)
mg_ledger_cases_command(_mg_ledger_extend6_cmd NAME ledger_extend_round6 CASES ${_e})
mg_ledger_case_files(_e extend 61 62 63 64 65 66 67)
mg_ledger_cases_command(_mg_ledger_amend_cmd NAME round6_amend_sequence CASES ${_e})
set_tests_properties(governance.ledger_validator governance.ledger_pass_rules governance.ledger_audit_rules
     PROPERTIES PASS_REGULAR_EXPRESSION "${_mg_ledger_pass}" TIMEOUT 600
    LABELS "governance;ledger_cpp")

# Chore 2026-12-08 (test robustness): every case-set test above runs mg_ledger with --root <this checkout> and the
# checkout as working directory, so they all read and rewrite the same git-answer cache file for this checkout in the
# temporary folder (mg-ledger-cpp-git-<hash>.json, tools/ledger/validate.cpp) and several run the same case files
# (governance.ledger_validator repeats validate cases of governance.r6_ledger_cpp_validate_diff). One shared
# RESOURCE_LOCK runs them one at a time with respect to each other only; unlike RUN_SERIAL (about 500 s of serial
# time at gate CG) the rest of the suite keeps running beside them.
set_tests_properties(governance.r6_ledger_cpp_validate_diff governance.r6_ledger_cpp_record_diff
    governance.r6_ledger_cpp_set_diff governance.r6_ledger_cpp_lint_diff governance.r6_mg_ledger_commands
    governance.ledger_validator governance.ledger_pass_rules governance.ledger_audit_rules
    PROPERTIES RESOURCE_LOCK mg_ledger_checkout_cases)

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

# Routine fix 2026-12-18: a ledger name with double quotes or % binds (the Windows command line cannot carry them).
if(Python3_EXECUTABLE)
    add_test(NAME governance.r6_ledger_cpp_bind_quotes
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DPYTHON=${Python3_EXECUTABLE}"
                "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/bind_quotes"
                -P "${_mg_ledger_dir}/bind_quotes.cmake")
    set_tests_properties(governance.r6_ledger_cpp_bind_quotes PROPERTIES
        PASS_REGULAR_EXPRESSION "bind_quotes.cmake: all cases ok" TIMEOUT 300 LABELS "governance;ledger_cpp")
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
# Batch ledger edits chore (docs/lab/engineering/rounds/closed-notes.md): allocate --from-tsv, amend-acceptance,
# note --from-tsv and respec --from-tsv on copies under the build tree
add_test(NAME governance.ledger_batch
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/ledger_batch" -P "${_mg_ledger_dir}/planning/batch.cmake")
set_tests_properties(governance.ledger_batch PROPERTIES
    PASS_REGULAR_EXPRESSION "batch.cmake: all [0-9]+ cases ok" TIMEOUT 1800 LABELS "governance;ledger_cpp")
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
# MG-142 FR-004, SC-002: the recorder of a finished CI run (refused states, commit mismatch, sha256 of the raw data) on the
# fixture exports under fixtures/ci; no network call.
add_test(NAME ledger_cpp.ci_evidence
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/ci_evidence" -P "${_mg_ledger_dir}/ci_evidence.cmake")
set_tests_properties(ledger_cpp.ci_evidence PROPERTIES
    PASS_REGULAR_EXPRESSION "ci_evidence.cmake: all cases ok" TIMEOUT 300 LABELS "ledger_cpp")
# MG-2151 (CAP-0519): outside references and licence labels are saved only with their origin, and `validate` names a stored one
# without it; on a planted ledger under the build tree.
add_test(NAME backlog.cap_0519.ac01_record_origin_datasheet_reference_li
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/references"
            -P "${_mg_ledger_dir}/references.cmake")
set_tests_properties(backlog.cap_0519.ac01_record_origin_datasheet_reference_li PROPERTIES
    PASS_REGULAR_EXPRESSION "references.cmake: all reference checks behave" TIMEOUT 300 LABELS "ledger_cpp")
# MG-3434: several writers at once, a held file and a crash between plan and ledger, on a ledger of three planted records, so
# that the gate can run them (crash.cmake on the real ledger takes minutes).
add_test(NAME ledger_cpp.no_lost_record
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/no_lost_record"
            "-DSTANDIN=$<TARGET_FILE:mg_start_failure_standin>" -P "${_mg_ledger_dir}/planning/small_ledger.cmake")
set_tests_properties(ledger_cpp.no_lost_record PROPERTIES
    PASS_REGULAR_EXPRESSION "small_ledger.cmake: all [0-9]+ cases ok" TIMEOUT 300 LABELS "ledger_cpp")
# MG-126: the pages that name a feature's test and evidence and what waits for the owner, on three planted records.
add_test(NAME ledger_cpp.report_pages
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/report_pages"
            -P "${_mg_ledger_dir}/planning/report_pages.cmake")
set_tests_properties(ledger_cpp.report_pages PROPERTIES
    PASS_REGULAR_EXPRESSION "report_pages.cmake: all [0-9]+ cases ok" TIMEOUT 300 LABELS "ledger_cpp")
# MG-652, MG-1086: what `mg_ledger premerge`, `lint` and `spec-lifecycle apply` promise to refuse, on small planted repositories
# under the build tree (their large case sets went with cf1b87619f). In the gate.
add_test(NAME ledger_cpp.premerge_refusals
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/premerge_refusals" -P "${_mg_ledger_dir}/premerge_refusals.cmake")
set_tests_properties(ledger_cpp.premerge_refusals PROPERTIES
    PASS_REGULAR_EXPRESSION "premerge_refusals.cmake: all cases passed" TIMEOUT 300 LABELS "ledger_cpp")
add_test(NAME ledger_cpp.spec_delete_refused
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>"
            "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/spec_delete_refused" -P "${_mg_ledger_dir}/spec_lifecycle/refusal.cmake")
set_tests_properties(ledger_cpp.spec_delete_refused PROPERTIES
    PASS_REGULAR_EXPRESSION "refusal.cmake: all [0-9]+ cases ok" TIMEOUT 300 LABELS "ledger_cpp")
# The whole check takes minutes and stays outside the gate; these two parts of it (a few seconds each) run in every gate.
foreach(_part saves race)
    add_test(NAME ledger_cpp.crash_${_part}
        COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}"
                "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/crash_${_part}" -DCASES=${_part} -P "${_mg_ledger_dir}/planning/crash.cmake")
    set_tests_properties(ledger_cpp.crash_${_part} PROPERTIES
        PASS_REGULAR_EXPRESSION "crash.cmake: all [0-9]+ cases ok" TIMEOUT 600 LABELS "ledger_cpp")
endforeach()
# Phase 2 wave 0 (owner decision 97, "### 5. Live ledger"): archived ledger rows, `mg_ledger compact` with its
# before/after comparison, restore/reopen, planted bad stubs and the readers (validate, backlog, views, premerge, lint,
# bind/record/set/wording) on a disposable repository under the build tree; the repository ledger is never read or
# written. Tooling self-test: labelled tooling, not a product guard.
add_test(NAME governance.ledger_archived_rows
    COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/archived_rows"
            -P "${_mg_ledger_dir}/archive/archive.cmake")
set_tests_properties(governance.ledger_archived_rows PROPERTIES
    PASS_REGULAR_EXPRESSION "archive.cmake: all [0-9]+ cases ok" TIMEOUT 600 LABELS "governance;ledger_cpp;tooling")
