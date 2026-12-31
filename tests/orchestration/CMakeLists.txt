# Per-area test list: orchestration (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-362: Qt-free structured result ingestion check (every preset incl. core-only).
mg_test_program(mg_core_tests result_ingestion_check core_standalone/result_ingestion_check.cpp)
target_link_libraries(result_ingestion_check PRIVATE mg_core)
mg_apply_flags(result_ingestion_check)
add_test(NAME core.result_ingestion COMMAND mg_core_tests result_ingestion_check)
set_tests_properties(core.result_ingestion PROPERTIES PASS_REGULAR_EXPRESSION "result_ingestion_check: OK")
# MG-2216: mg.role.result/2 claims (Qt-free core check)
mg_test_program(mg_core_tests mg2216_claims_check core_standalone/mg2216_claims_check.cpp)
target_link_libraries(mg2216_claims_check PRIVATE mg_core)
mg_apply_flags(mg2216_claims_check)
add_test(NAME core.mg2216_role_result_claims COMMAND mg_core_tests mg2216_claims_check)
set_tests_properties(core.mg2216_role_result_claims PROPERTIES PASS_REGULAR_EXPRESSION "mg2216_claims_check: OK")

# MG-363: Qt-free candidate storage check (every preset incl. core-only).
mg_test_program(mg_core_tests candidate_store_check core_standalone/candidate_store_check.cpp)
target_link_libraries(candidate_store_check PRIVATE mg_core)
mg_apply_flags(candidate_store_check)
add_test(NAME core.candidate_store COMMAND mg_core_tests candidate_store_check)
set_tests_properties(core.candidate_store PROPERTIES PASS_REGULAR_EXPRESSION "candidate_store_check: OK")

# MG-364: Qt-free dependency invalidation check (every preset incl. core-only).
mg_test_program(mg_core_tests dependency_invalidation_check core_standalone/dependency_invalidation_check.cpp)
target_link_libraries(dependency_invalidation_check PRIVATE mg_core)
mg_apply_flags(dependency_invalidation_check)
add_test(NAME core.dependency_invalidation COMMAND mg_core_tests dependency_invalidation_check)
set_tests_properties(core.dependency_invalidation PROPERTIES PASS_REGULAR_EXPRESSION "dependency_invalidation_check: OK")

# MG-365: Qt-free conflict resolution check (every preset incl. core-only).
mg_test_program(mg_core_tests conflict_resolution_check core_standalone/conflict_resolution_check.cpp)
target_link_libraries(conflict_resolution_check PRIVATE mg_core)
mg_apply_flags(conflict_resolution_check)
add_test(NAME core.conflict_resolution COMMAND mg_core_tests conflict_resolution_check)
set_tests_properties(core.conflict_resolution PROPERTIES PASS_REGULAR_EXPRESSION "conflict_resolution_check: OK")

# MG-366: Qt-free manual edit synchronization check (every preset incl. core-only).
mg_test_program(mg_core_tests edit_sync_check core_standalone/edit_sync_check.cpp)
target_link_libraries(edit_sync_check PRIVATE mg_core)
mg_apply_flags(edit_sync_check)
add_test(NAME core.edit_sync COMMAND mg_core_tests edit_sync_check)
set_tests_properties(core.edit_sync PROPERTIES PASS_REGULAR_EXPRESSION "edit_sync_check: OK")

# MG-368: Qt-free collaborative mode check (every preset incl. core-only).
mg_test_program(mg_core_tests collaborative_mode_check core_standalone/collaborative_mode_check.cpp)
target_link_libraries(collaborative_mode_check PRIVATE mg_core)
mg_apply_flags(collaborative_mode_check)
add_test(NAME core.collaborative_mode COMMAND mg_core_tests collaborative_mode_check)
set_tests_properties(core.collaborative_mode PROPERTIES PASS_REGULAR_EXPRESSION "collaborative_mode_check: OK")

# MG-369: Qt-free autonomous mode check (every preset incl. core-only).
mg_test_program(mg_core_tests autonomous_mode_check core_standalone/autonomous_mode_check.cpp)
target_link_libraries(autonomous_mode_check PRIVATE mg_core)
mg_apply_flags(autonomous_mode_check)
add_test(NAME core.autonomous_mode COMMAND mg_core_tests autonomous_mode_check)
set_tests_properties(core.autonomous_mode PROPERTIES PASS_REGULAR_EXPRESSION "autonomous_mode_check: OK")

# MG-370: Qt-free pause and resume check (every preset incl. core-only).
mg_test_program(mg_core_tests pause_resume_check core_standalone/pause_resume_check.cpp)
target_link_libraries(pause_resume_check PRIVATE mg_core)
mg_apply_flags(pause_resume_check)
add_test(NAME core.pause_resume COMMAND mg_core_tests pause_resume_check)
set_tests_properties(core.pause_resume PROPERTIES PASS_REGULAR_EXPRESSION "pause_resume_check: OK")

# MG-2788 (extends MG-370) backlog.r8_515.ac01: resume never resends a single provider request (unknown, incomplete, in
# flight at a stop) through PauseControl and SessionControls; a planted re-send is caught. Mock sender, no provider, no key.
mg_test_program(mg_core_tests mg2788_resume_no_resend_check core_standalone/mg2788_resume_no_resend_check.cpp)
target_link_libraries(mg2788_resume_no_resend_check PRIVATE mg_core)
mg_apply_flags(mg2788_resume_no_resend_check)
add_test(NAME backlog.r8_515.ac01 COMMAND mg_core_tests mg2788_resume_no_resend_check)
set_tests_properties(backlog.r8_515.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2788_resume_no_resend_check: OK" TIMEOUT 300)

# MG-371: Qt-free cancellation check (every preset incl. core-only).
mg_test_program(mg_core_tests cancellation_check core_standalone/cancellation_check.cpp)
target_link_libraries(cancellation_check PRIVATE mg_core)
mg_apply_flags(cancellation_check)
add_test(NAME core.cancellation COMMAND mg_core_tests cancellation_check)
set_tests_properties(core.cancellation PROPERTIES PASS_REGULAR_EXPRESSION "cancellation_check: OK")

# MG-367: Qt-free guided mode check (every preset incl. core-only).
mg_test_program(mg_core_tests guided_mode_check core_standalone/guided_mode_check.cpp)
target_link_libraries(guided_mode_check PRIVATE mg_core)
mg_apply_flags(guided_mode_check)
add_test(NAME core.guided_mode COMMAND mg_core_tests guided_mode_check)
set_tests_properties(core.guided_mode PROPERTIES PASS_REGULAR_EXPRESSION "guided_mode_check: OK")
# MG-2468 (specs/2468-mg-2468-extends-mg-367-guided-mode): the person's edit of a waiting candidate (AC-1), plan
# revisions need a new approval (AC-3), guided ingestion never touches main (AC-4) and the mode-by-move matrix.
add_test(NAME backlog.r8_195.ac03 COMMAND mg_core_tests guided_mode_check ac03)
set_tests_properties(backlog.r8_195.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "guided_mode_check ac03: OK")
mg_test_program(mg_core_tests guided_edit_check core_standalone/guided_edit_check.cpp)
target_link_libraries(guided_edit_check PRIVATE mg_core)
mg_apply_flags(guided_edit_check)
add_test(NAME core.guided_edit COMMAND mg_core_tests guided_edit_check)
set_tests_properties(core.guided_edit PROPERTIES PASS_REGULAR_EXPRESSION "guided_edit_check: OK")
add_test(NAME backlog.r8_195.ac01 COMMAND mg_core_tests guided_edit_check ac01)
set_tests_properties(backlog.r8_195.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "guided_edit_check ac01: OK")
add_test(NAME backlog.r8_195.ac04 COMMAND mg_core_tests guided_edit_check ac04)
set_tests_properties(backlog.r8_195.ac04 PROPERTIES PASS_REGULAR_EXPRESSION "guided_edit_check ac04: OK")
mg_test_program(mg_core_tests mode_matrix_check core_standalone/mode_matrix_check.cpp)
target_link_libraries(mode_matrix_check PRIVATE mg_core)
mg_apply_flags(mode_matrix_check)
add_test(NAME core.mode_transition_matrix COMMAND mg_core_tests mode_matrix_check)
set_tests_properties(core.mode_transition_matrix PROPERTIES PASS_REGULAR_EXPRESSION "mode_matrix_check: OK")

# MG-590: Qt-free AI connection status state machine (every preset incl. core-only).
mg_test_program(mg_core_tests connection_status_check core_standalone/connection_status_check.cpp)
target_link_libraries(connection_status_check PRIVATE mg_core)
mg_apply_flags(connection_status_check)
add_test(NAME core.connection_status COMMAND mg_core_tests connection_status_check)
set_tests_properties(core.connection_status PROPERTIES PASS_REGULAR_EXPRESSION "connection_status_check: OK")

# MG-591: Qt-free "what is sent and to whom" generator checked against the request builder (every preset incl. core-only).
mg_test_program(mg_core_tests privacy_summary_check core_standalone/privacy_summary_check.cpp)
target_link_libraries(privacy_summary_check PRIVATE mg_core)
mg_apply_flags(privacy_summary_check)
add_test(NAME core.privacy_summary COMMAND mg_core_tests privacy_summary_check)
set_tests_properties(core.privacy_summary PROPERTIES PASS_REGULAR_EXPRESSION "privacy_summary_check: OK")

# MG-3551: names that come from files stand as one plain line each in what the AI reads; the notes stay.
mg_test_program(mg_core_tests plain_names_check core_standalone/plain_names_check.cpp)
target_link_libraries(plain_names_check PRIVATE mg_core)
mg_apply_flags(plain_names_check)
add_test(NAME backlog.mg_3551.ac01_names_are_plain_for_ai COMMAND mg_core_tests plain_names_check)
set_tests_properties(backlog.mg_3551.ac01_names_are_plain_for_ai PROPERTIES PASS_REGULAR_EXPRESSION "plain_names_check: OK")
# MG-3551: the requests that are really sent, and an answer that names one of two tracks with equal names. Written and compiled, not run.
mg_test_program(mg_core_tests sent_names_check core_standalone/sent_names_check.cpp)
target_link_libraries(sent_names_check PRIVATE mg_core)
mg_apply_flags(sent_names_check)
add_test(NAME backlog.mg_3551.ac02_sent_requests_are_plain COMMAND mg_core_tests sent_names_check)
set_tests_properties(backlog.mg_3551.ac02_sent_requests_are_plain PROPERTIES PASS_REGULAR_EXPRESSION "sent_names_check: OK")

# Chore F6-1: redactText on long input never crashes or leaks (libstdc++/libc++ regex recursion; every preset incl. core-only).
mg_test_program(mg_core_tests redaction_long_input_check core_standalone/redaction_long_input_check.cpp)
target_link_libraries(redaction_long_input_check PRIVATE mg_core)
mg_apply_flags(redaction_long_input_check)
# MG-3520: CI time measured 2026-12-15..18 (specs/3520-mg-3520-redaction-test-margin): longest 0.69 s windows-ci, 0.31 s
# linux-ci, 0.13 s macos-ci, so the 600 s limit is more than 800 times the longest; inputs unchanged.
add_test(NAME core.redaction_long_input COMMAND mg_core_tests redaction_long_input_check)
set_tests_properties(core.redaction_long_input PROPERTIES PASS_REGULAR_EXPRESSION "redaction_long_input_check: OK" TIMEOUT 600)

# MG-1031: the boundary secret scanner never redacts less than the retired regular expressions (oracle parity with the
# reviewed differences of tests/fixtures/privacy/mg1031-expected-differences.tsv; differences.tsv under the build tree).
mg_test_program(mg_core_tests redaction_parity_check core_standalone/redaction_parity_check.cpp)
target_link_libraries(redaction_parity_check PRIVATE mg_core)
mg_apply_flags(redaction_parity_check)
add_test(NAME core.redaction_parity COMMAND mg_core_tests redaction_parity_check
         ${PROJECT_SOURCE_DIR}/tests/fixtures/privacy/mg1031-expected-differences.tsv ${CMAKE_BINARY_DIR}/mg1031_parity)
set_tests_properties(core.redaction_parity PROPERTIES PASS_REGULAR_EXPRESSION "redaction_parity_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests secret_scan_check core_standalone/secret_scan_check.cpp)
target_link_libraries(secret_scan_check PRIVATE mg_core)
mg_apply_flags(secret_scan_check)
# MG-1078: mg.auth/1 authorization record and the consent policy table (Qt-free).
mg_test_program(mg_core_tests auth_record_check core_standalone/auth_record_check.cpp)
target_link_libraries(auth_record_check PRIVATE mg_core)
mg_apply_flags(auth_record_check)
add_test(NAME core.auth_record_parse COMMAND mg_core_tests auth_record_check parse)
add_test(NAME core.auth_record_check COMMAND mg_core_tests auth_record_check check)
add_test(NAME core.consent_policy_table COMMAND mg_core_tests auth_record_check consent_table)
set_tests_properties(core.auth_record_parse core.auth_record_check core.consent_policy_table PROPERTIES PASS_REGULAR_EXPRESSION "auth_record_check: OK")
# MG-1079: request deadline against the campaign end, provider budget concurrency over separate ledger handles and
# crash recovery of open reservations (Qt-free).
mg_test_program(mg_core_tests budget_limits_check core_standalone/budget_limits_check.cpp)
target_link_libraries(budget_limits_check PRIVATE mg_core)
mg_apply_flags(budget_limits_check)
add_test(NAME core.budget_deadline COMMAND mg_core_tests budget_limits_check deadline)
add_test(NAME core.provider_budget_concurrency COMMAND mg_core_tests budget_limits_check provider_budget_concurrency)
add_test(NAME core.provider_budget_crash COMMAND mg_core_tests budget_limits_check provider_budget_crash)
# MG-1079b: the budget profile reader (17 malformed classes) and owner-only share openings, key-ring hard stop override.
add_test(NAME core.budget_profile_parse COMMAND mg_core_tests budget_limits_check profile_parse)
# MG-4650: the person's limits against what the song used in all its studio windows since the newest renewal, per way.
foreach(_ss restart_requests restart_tokens restart_cost renewal_start no_renewal_all open_rows_count unknown_cost_refuses other_way_free
            old_labels check_same_verdict two_windows_race many_periods_time no_span_unchanged unreadable_refuses adopted_span
            old_history_not_counted new_count_this_song open_before_start_counts refusal_names_way count_unreadable_refused clock_behind_refused
            clock_ahead_then_right renewal_clock_behind)
    add_test(NAME backlog.mg_4650.core_${_ss} COMMAND mg_core_tests budget_limits_check song_span ${_ss})
    set_tests_properties(backlog.mg_4650.core_${_ss} PROPERTIES PASS_REGULAR_EXPRESSION "budget_limits_check: OK" TIMEOUT 300)
endforeach()
# MG-5309: the refusals of the count that all songs without a song folder share.
add_test(NAME backlog.mg_5309.core_words COMMAND mg_core_tests budget_limits_check song_span songs_without_folder)
set_tests_properties(backlog.mg_5309.core_words PROPERTIES PASS_REGULAR_EXPRESSION "budget_limits_check: OK" TIMEOUT 300)
add_test(NAME core.budget_share_open COMMAND mg_core_tests budget_limits_check share_open)
# MG-1363 (CAP-0077) ac02: a 429 under the no-resend arm policy with the hold option: kept, waited out, never resent or rolled.
# MG-4822: a wait that is too long is refused at once and not forgotten (the same case of the same program).
add_test(NAME backlog.mg_4822.ac02_long_wait_refused COMMAND mg_core_tests budget_limits_check rate_limit_arm_wait)
set_tests_properties(backlog.mg_4822.ac02_long_wait_refused PROPERTIES PASS_REGULAR_EXPRESSION "budget_limits_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0077.ac02_rate_limit_arm_wait COMMAND mg_core_tests budget_limits_check rate_limit_arm_wait)
set_tests_properties(backlog.cap_0077.ac02_rate_limit_arm_wait PROPERTIES PASS_REGULAR_EXPRESSION "budget_limits_check: OK" TIMEOUT 300)
set_tests_properties(core.budget_deadline core.provider_budget_concurrency core.provider_budget_crash
                     core.budget_profile_parse core.budget_share_open PROPERTIES
                     PASS_REGULAR_EXPRESSION "budget_limits_check: OK")
# MG-1080: bounded redacted record text and the leak check of paid-route records (Qt-free).
mg_test_program(mg_core_tests leak_check_check core_standalone/leak_check_check.cpp)
target_link_libraries(leak_check_check PRIVATE mg_core)
mg_apply_flags(leak_check_check)
add_test(NAME core.record_text_bounds COMMAND mg_core_tests leak_check_check bounds)
add_test(NAME core.leak_check COMMAND mg_core_tests leak_check_check scan)
set_tests_properties(core.record_text_bounds core.leak_check PROPERTIES PASS_REGULAR_EXPRESSION "leak_check_check: OK")
foreach(_mg1031_case golden unicode adversarial mask)
  add_test(NAME core.secret_scan_${_mg1031_case} COMMAND mg_core_tests secret_scan_check ${_mg1031_case})
  set_tests_properties(core.secret_scan_${_mg1031_case} PROPERTIES PASS_REGULAR_EXPRESSION "secret_scan_check: OK" TIMEOUT 600)
endforeach()
