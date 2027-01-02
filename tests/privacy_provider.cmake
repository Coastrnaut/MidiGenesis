# Privacy and provider group (Wave 1: MG-2299, MG-2574, MG-2620, MG-2623, MG-1325, MG-1330). Included from
# tests/CMakeLists.txt. Qt-free checks of the group; planted inputs, mocks and replays only - no provider is contacted.

# MG-2299 (R8-026, extends MG-062): local request status names unavailable, slow and cancelled.
mg_test_program(mg_core_tests local_request_status_check core_standalone/local_request_status_check.cpp)
target_link_libraries(local_request_status_check PRIVATE mg_core)
mg_apply_flags(local_request_status_check)
add_test(NAME backlog.r8_026.ac01 COMMAND mg_core_tests local_request_status_check)
set_tests_properties(backlog.r8_026.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "local_request_status_check: OK" TIMEOUT 300)

# MG-2574 (R8-301, extends MG-585): a declined consent prompt is an announced consent_declined fallback.
mg_test_program(mg_core_tests online_offer_consent_declined_check core_standalone/online_offer_consent_declined_check.cpp)
target_link_libraries(online_offer_consent_declined_check PRIVATE mg_core)
mg_apply_flags(online_offer_consent_declined_check)
add_test(NAME core.online_offer_consent_declined COMMAND mg_core_tests online_offer_consent_declined_check)
set_tests_properties(core.online_offer_consent_declined PROPERTIES PASS_REGULAR_EXPRESSION "online_offer_consent_declined_check: OK" TIMEOUT 300)

# MG-2620 (R8-347, extends MG-657): every audit record joins the sent effort with the served and requested model.
mg_test_program(mg_core_tests sent_effort_audit_check core_standalone/sent_effort_audit_check.cpp)
target_link_libraries(sent_effort_audit_check PRIVATE mg_core)
mg_apply_flags(sent_effort_audit_check)
add_test(NAME backlog.r8_347.ac01 COMMAND mg_core_tests sent_effort_audit_check)
set_tests_properties(backlog.r8_347.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "sent_effort_audit_check: OK" TIMEOUT 300)

# MG-1330 (CAP-0044, AC-1): the batch route needs opt-in, consent and a passed cap check; the cache option is hashed.
mg_test_program(mg_core_tests batch_route_check core_standalone/batch_route_check.cpp)
target_link_libraries(batch_route_check PRIVATE mg_core)
mg_apply_flags(batch_route_check)
add_test(NAME backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout COMMAND mg_core_tests batch_route_check)
set_tests_properties(backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout PROPERTIES
                     PASS_REGULAR_EXPRESSION "batch_route_check: OK" TIMEOUT 300)

# MG-1329 (CAP-0043, FR-012/013): a paid batch answer of another model is kept, named and booked at the higher price.
mg_test_program(mg_core_tests batch_other_model_check core_standalone/batch_other_model_check.cpp)
target_link_libraries(batch_other_model_check PRIVATE mg_core)
mg_apply_flags(batch_other_model_check)
add_test(NAME backlog.cap_0043.us4_batch_answer_other_model COMMAND mg_core_tests batch_other_model_check)
set_tests_properties(backlog.cap_0043.us4_batch_answer_other_model PROPERTIES
                     PASS_REGULAR_EXPRESSION "batch_other_model_check: OK" TIMEOUT 300)

# MG-3801 (CAP-0044, AC-4): a batch offer states how long the provider keeps the data, with source and date, or is refused.
mg_test_program(mg_core_tests batch_retention_check core_standalone/batch_retention_check.cpp)
target_link_libraries(batch_retention_check PRIVATE mg_core)
mg_apply_flags(batch_retention_check)
add_test(NAME backlog.cap_0044.ac08_batch_offer_states_retention COMMAND mg_core_tests batch_retention_check)
set_tests_properties(backlog.cap_0044.ac08_batch_offer_states_retention PROPERTIES
                     PASS_REGULAR_EXPRESSION "batch_retention_check: OK" TIMEOUT 300)

# MG-1330 (CAP-0044, AC-2): the uncached-equivalent counter and the worst case of a cached request.
mg_test_program(mg_core_tests uncached_equivalent_check core_standalone/uncached_equivalent_check.cpp)
target_link_libraries(uncached_equivalent_check PRIVATE mg_core)
mg_apply_flags(uncached_equivalent_check)
add_test(NAME core.uncached_equivalent COMMAND mg_core_tests uncached_equivalent_check)
set_tests_properties(core.uncached_equivalent PROPERTIES PASS_REGULAR_EXPRESSION "uncached_equivalent_check: OK" TIMEOUT 300)

# MG-1330 (CAP-0044, AC-4): writes planted study usage rows for tests/evidence/token_bound/cache_write.cmake.
mg_test_program(mg_core_tests study_cache_write_check core_standalone/study_cache_write_check.cpp)
target_link_libraries(study_cache_write_check PRIVATE mg_core)
mg_apply_flags(study_cache_write_check)

# MG-3798 (R8-347): served and pinned model names in every call record and in the comparison of two drafts.
mg_test_program(mg_core_tests model_names_check core_standalone/model_names_check.cpp)
target_link_libraries(model_names_check PRIVATE mg_core)
mg_apply_flags(model_names_check)
add_test(NAME backlog.r8_347.ac03_every_output_carries_both COMMAND mg_core_tests model_names_check outputs)
add_test(NAME backlog.r8_347.ac04_two_models_per_draft_provenance COMMAND mg_core_tests model_names_check drafts)
set_tests_properties(backlog.r8_347.ac03_every_output_carries_both backlog.r8_347.ac04_two_models_per_draft_provenance PROPERTIES TIMEOUT 300)

# MG-2535 part 1 (R8-262, extends MG-490): the archive-open report states lost music apart from unavailable transcripts
# (ac01) and the audit row links to the accepted version without private text (ac03)
# (specs/2535-mg-2535-extends-mg-490-audit-persistence-privacy-provider-consent-or).
mg_test_program(mg_core_tests archive_open_report_check core_standalone/archive_open_report_check.cpp)
target_link_libraries(archive_open_report_check PRIVATE mg_core)
mg_apply_flags(archive_open_report_check)
add_test(NAME backlog.r8_262.ac01 COMMAND mg_core_tests archive_open_report_check ac01)
add_test(NAME backlog.r8_262.ac03 COMMAND mg_core_tests archive_open_report_check ac03)
set_tests_properties(backlog.r8_262.ac01 backlog.r8_262.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "archive_open_report_check: OK" TIMEOUT 300)
# MG-2577 (extends MG-588): a local context too small for one planned request is warned (ac01, with the planted
# always-fits rule refused); the chosen model's limits are the provider's, the person's or "unknown" with the working
# assumption named apart, after newest-Opus selection skips a retired model (ac02)
# (specs/2577-mg-2577-extends-mg-588-automatic-provider-parameters-privacy-provide).
mg_test_program(mg_core_tests provider_limits_check core_standalone/provider_limits_check.cpp)
target_link_libraries(provider_limits_check PRIVATE mg_core)
mg_apply_flags(provider_limits_check)
add_test(NAME backlog.r8_304.ac01 COMMAND mg_core_tests provider_limits_check ac01)
add_test(NAME backlog.r8_304.ac02 COMMAND mg_core_tests provider_limits_check ac02)
set_tests_properties(backlog.r8_304.ac01 backlog.r8_304.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "provider_limits_check: OK" TIMEOUT 300)
# MG-1373 (CAP-0087 AC-1): a reply saved before the runner ended is checked against its receipt and kept, never resent;
# a crash before any reply stays uncertain at its bound; stale or mismatched replies are refused by name.
mg_test_program(mg_core_tests factory_reply_recovery_check core_standalone/factory_reply_recovery_check.cpp)
target_link_libraries(factory_reply_recovery_check PRIVATE mg_core)
mg_apply_flags(factory_reply_recovery_check)
add_test(NAME backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r COMMAND mg_core_tests factory_reply_recovery_check)
set_tests_properties(backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r PROPERTIES
    PASS_REGULAR_EXPRESSION "factory_reply_recovery_check: OK" TIMEOUT 300)
# MG-1362 (CAP-0076 AC-2 core): the retirement date from the model list, kept only when stated, and its six screen lines.
add_test(NAME backlog.cap_0076.ac02_core_retirement_metadata COMMAND mg_core_tests provider_limits_check cap0076_ac02)
set_tests_properties(backlog.cap_0076.ac02_core_retirement_metadata PROPERTIES PASS_REGULAR_EXPRESSION "provider_limits_check: OK" TIMEOUT 300)
# MG-2641 part 1 (extends MG-674): the brief re-check on the delivered MIDI files read back refuses a moved key whatever
# the revision asserts, with a planted declared-key rule refused (ac01); the MG-1279 command-line check of
# `studio song create --accept-plan-value` is the AC-5 proof, run on its own work folder (ac05)
# (specs/2641-mg-2641-extends-mg-674-brief-constraint-re-check-gate-privacy-provid).
mg_test_program(mg_core_tests delivered_notes_recheck_check orchestration/recheck/delivered_notes_recheck_check.cpp)
target_link_libraries(delivered_notes_recheck_check PRIVATE mg_core)
mg_apply_flags(delivered_notes_recheck_check)
add_test(NAME backlog.r8_368.ac01 COMMAND mg_core_tests delivered_notes_recheck_check)
set_tests_properties(backlog.r8_368.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "delivered_notes_recheck_check: OK" TIMEOUT 300)
add_test(NAME backlog.r8_368.ac05 COMMAND mg_core_tests studio_song_accept_plan_value_check "${CMAKE_CURRENT_BINARY_DIR}/backlog_r8_368_ac05")
set_tests_properties(backlog.r8_368.ac05 PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_accept_plan_value_check: OK" TIMEOUT 600)
# MG-2480 (extends MG-388, with MG-488 and MG-690): the consent preview's shared-field rows are read from the request
# itself, summary-only and selected-bars, a private region stays out under a shared title, a planted hand-written list is
# refused (ac01); a refused promotion keeps its conflict reasons beside source, base, target and candidate and writes
# nothing, a committed one keeps its lineage after reopening (ac02)
# (specs/2480-mg-2480-extends-mg-388-candidate-promotion-privacy-provider-consent).
mg_test_program(mg_core_tests shared_fields_preview_check core_standalone/shared_fields_preview_check.cpp)
target_link_libraries(shared_fields_preview_check PRIVATE mg_core)
mg_apply_flags(shared_fields_preview_check)
add_test(NAME backlog.r8_207.ac01 COMMAND mg_core_tests shared_fields_preview_check ac01)
add_test(NAME backlog.r8_207.ac02 COMMAND mg_core_tests shared_fields_preview_check ac02)
set_tests_properties(backlog.r8_207.ac01 backlog.r8_207.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "shared_fields_preview_check: OK" TIMEOUT 300)
# MG-1306 (specs/1306-mg-1306-privacy-provider-provider-request-send-preview-paylo-2): a private harmony track's bars are
# said to be unknown and carry no chord claim (ac01); a local marker names the private track and never reaches the request (ac02).
add_test(NAME backlog.cap_0020.ac01_private_harmony_said_unknown COMMAND mg_core_tests shared_fields_preview_check cap0020_ac01)
add_test(NAME backlog.cap_0020.ac02_local_marker_never_on_wire COMMAND mg_core_tests shared_fields_preview_check cap0020_ac02)
set_tests_properties(backlog.cap_0020.ac01_private_harmony_said_unknown backlog.cap_0020.ac02_local_marker_never_on_wire PROPERTIES
                     PASS_REGULAR_EXPRESSION "shared_fields_preview_check: OK" TIMEOUT 300)
# MG-2580 (extends MG-590, with MG-2299): a remote timeout reads "no answer in time", a connection failure "not
# reachable", in the status and the announcement; both keep the offline fallback and Retry; the local names stay; a
# planted MG-590 mapping (timeout shown as not reachable) is refused (ac01). The studio-window proof with the send count
# around Retry is test_connection_timeout_status (tests/gui)
# (specs/2580-mg-2580-extends-mg-590-connection-status-and-fallback-privacy-provid).
mg_test_program(mg_core_tests connection_timeout_check core_standalone/connection_timeout_check.cpp)
target_link_libraries(connection_timeout_check PRIVATE mg_core)
mg_apply_flags(connection_timeout_check)
add_test(NAME backlog.r8_307.ac01 COMMAND mg_core_tests connection_timeout_check)
set_tests_properties(backlog.r8_307.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "connection_timeout_check: OK" TIMEOUT 300)
# MG-2646 (extends MG-677): the content-free audit export carries the effort actually sent and the served identity per
# call and counts them per configuration (ac01), and served versus requested model per call (ac03). MG-2647 part 1:
# every exported call field is a value or named in `unavailable`, with fingerprint, build, selection and pin state
# (ac07). Planted keys, paths, prompts and hashes never appear; planted export faults are caught
# (specs/2646-mg-2646-extends-mg-677-audit-export-sent-effort-served-identity,
#  specs/2647-mg-2647-extends-mg-677-audit-export-per-call-values-or-unavailable).
mg_test_program(mg_core_tests audit_export_identity_check ai/audit/audit_export_identity_check.cpp)
target_link_libraries(audit_export_identity_check PRIVATE mg_core)
mg_apply_flags(audit_export_identity_check)
add_test(NAME backlog.r8_373.ac01 COMMAND mg_core_tests audit_export_identity_check ac01)
add_test(NAME backlog.r8_373.ac03 COMMAND mg_core_tests audit_export_identity_check ac03)
add_test(NAME backlog.r8_374.ac07 COMMAND mg_core_tests audit_export_identity_check ac07)
add_test(NAME backlog.mg5035.not_sent_costs_nothing COMMAND mg_core_tests audit_export_identity_check not_sent)
set_tests_properties(backlog.mg5035.not_sent_costs_nothing PROPERTIES PASS_REGULAR_EXPRESSION "audit_export_identity_check: OK" TIMEOUT 300)
set_tests_properties(backlog.r8_373.ac01 backlog.r8_373.ac03 backlog.r8_374.ac07 PROPERTIES
    PASS_REGULAR_EXPRESSION "audit_export_identity_check: OK" TIMEOUT 300)

# MG-2530 (R8-257, extends MG-486): a consent grant records the rights confirmation for imported material; only such a
# grant covers it (planted MG-486 rule refused).
mg_test_program(mg_core_tests mg2530_consent_rights_check core_standalone/mg2530_consent_rights_check.cpp)
target_link_libraries(mg2530_consent_rights_check PRIVATE mg_core)
mg_apply_flags(mg2530_consent_rights_check)
add_test(NAME backlog.r8_257.ac01 COMMAND mg_core_tests mg2530_consent_rights_check "${CMAKE_CURRENT_BINARY_DIR}/mg2530_consent_rights_work")
set_tests_properties(backlog.r8_257.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2530_consent_rights_check: OK" TIMEOUT 300)

# MG-4201: a consent read survives the moment another program's write replaces the store (Windows); a store that stays
# unopenable is still refused and never counts as consent; writes at once lose nothing. Planted fault: one attempt.
mg_test_program(mg_core_tests mg4201_consent_read_check core_standalone/mg4201_consent_read_check.cpp)
target_link_libraries(mg4201_consent_read_check PRIVATE mg_core)
mg_apply_flags(mg4201_consent_read_check)
add_test(NAME backlog.mg4201.ac02_held_open_read COMMAND mg_core_tests mg4201_consent_read_check held "${CMAKE_CURRENT_BINARY_DIR}/mg4201_consent_read_work")
add_test(NAME backlog.mg4201.ac03_unreadable_refused COMMAND mg_core_tests mg4201_consent_read_check unreadable "${CMAKE_CURRENT_BINARY_DIR}/mg4201_consent_read_work")
add_test(NAME backlog.mg4201.ac04_no_consent_lost COMMAND mg_core_tests mg4201_consent_read_check no_loss "${CMAKE_CURRENT_BINARY_DIR}/mg4201_consent_read_work")
set_tests_properties(backlog.mg4201.ac02_held_open_read PROPERTIES PASS_REGULAR_EXPRESSION "mg4201_consent_read_check: OK held" TIMEOUT 300)
set_tests_properties(backlog.mg4201.ac03_unreadable_refused PROPERTIES PASS_REGULAR_EXPRESSION "mg4201_consent_read_check: OK unreadable" TIMEOUT 300)
set_tests_properties(backlog.mg4201.ac04_no_consent_lost PROPERTIES PASS_REGULAR_EXPRESSION "mg4201_consent_read_check: OK no_loss" TIMEOUT 300)

# MG-4794: an update of the consent store keeps the entries and members that this build doesn't know.
mg_test_program(mg_core_tests mg4794_consent_unknown_check core_standalone/mg4794_consent_unknown_check.cpp)
target_link_libraries(mg4794_consent_unknown_check PRIVATE mg_core)
mg_apply_flags(mg4794_consent_unknown_check)
add_test(NAME backlog.mg4794.keeps_unknown COMMAND mg_core_tests mg4794_consent_unknown_check "${CMAKE_CURRENT_BINARY_DIR}/mg4794_consent_unknown_work")
set_tests_properties(backlog.mg4794.keeps_unknown PROPERTIES PASS_REGULAR_EXPRESSION "mg4794_consent_unknown_check: OK" TIMEOUT 300)

# MG-4365: a withdrawn consent never comes back by itself: the record of withdrawals beside the consent store, two real
# processes, every way that a song goes to an AI except Claude Code's window (tests/qt). The two cases of the command
# `studio consent withdraw` run the built program and are registered in tests/cli/studio/consent/consent.cmake.
mg_test_program(mg_core_tests mg4365_withdrawal_check core_standalone/mg4365_withdrawal_check.cpp)
target_link_libraries(mg4365_withdrawal_check PRIVATE mg_core)
mg_apply_flags(mg4365_withdrawal_check)
foreach(_case no_withdrawal_is_lost withdrawn_stays_withdrawn bytes_as_before in_doubt_asks lock_has_an_owner)
    add_test(NAME backlog.mg_4365.${_case} COMMAND mg_core_tests mg4365_withdrawal_check ${_case} "${CMAKE_CURRENT_BINARY_DIR}/mg4365_withdrawal_work")
    set_tests_properties(backlog.mg_4365.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4365_withdrawal_check: OK ${_case}" TIMEOUT 300)
endforeach()
if(MIDIGENESIS_BUILD_QT)  # the window: Claude Code here, the provider ways in test_consent_gate
    add_test(NAME backlog.mg_4365.open_window_obeys COMMAND mg_qt_tests test_claude_cli_studio_route openWindowObeysAWithdrawalMadeElsewhere)
    set_tests_properties(backlog.mg_4365.open_window_obeys PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
add_test(NAME backlog.mg_4365.readers_use_the_rule COMMAND mg_core_tests mg4365_withdrawal_check readers_use_the_rule
         "${CMAKE_CURRENT_BINARY_DIR}/mg4365_withdrawal_work" "${CMAKE_SOURCE_DIR}")
set_tests_properties(backlog.mg_4365.readers_use_the_rule PROPERTIES PASS_REGULAR_EXPRESSION "mg4365_withdrawal_check: OK readers_use_the_rule" TIMEOUT 300)

# MG-2529 (R8-256, extends MG-485): retained context, the per-call cost policy and the call breaker inside the one
# reservation transaction (ac01), read-only plan eligibility and liveness (ac02), the uncertainty view (ac03).
mg_test_program(mg_core_tests budget_guards_check core_standalone/budget_guards_check.cpp)
target_link_libraries(budget_guards_check PRIVATE mg_core)
mg_apply_flags(budget_guards_check)
foreach(_part ac01 ac02 ac03)
    add_test(NAME backlog.r8_256.${_part} COMMAND mg_core_tests budget_guards_check ${_part})
    set_tests_properties(backlog.r8_256.${_part} PROPERTIES PASS_REGULAR_EXPRESSION "budget_guards_check: OK" TIMEOUT 300)
endforeach()

# MG-2354 (R8-081, extends MG-177): every planned musical unit counted once (ac01) and a sent, possibly processed request
# held for the person, never repeated (ac02). Scripted and fault-injection mocks with a fake clock.
mg_test_program(mg_core_tests outcome_denominator_check core_standalone/outcome_denominator_check.cpp)
target_link_libraries(outcome_denominator_check PRIVATE mg_core)
mg_apply_flags(outcome_denominator_check)
add_test(NAME backlog.r8_081.ac01 COMMAND mg_core_tests outcome_denominator_check tally)
add_test(NAME backlog.r8_081.ac02 COMMAND mg_core_tests outcome_denominator_check resend)
set_tests_properties(backlog.r8_081.ac01 backlog.r8_081.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "outcome_denominator_check: OK" TIMEOUT 300)

# MG-2518 (R8-245, extends MG-461): handed-off work launches on its approved route (ac01) and its first result names the
# approval (ac02). Memory store and scripted Mock providers only.
mg_test_program(mg_core_tests handoff_launch_check core_standalone/handoff_launch_check.cpp)
target_link_libraries(handoff_launch_check PRIVATE mg_core)
mg_apply_flags(handoff_launch_check)
foreach(_part ac01 ac02)
    add_test(NAME backlog.r8_245.${_part} COMMAND mg_core_tests handoff_launch_check ${_part})
    set_tests_properties(backlog.r8_245.${_part} PROPERTIES PASS_REGULAR_EXPRESSION "handoff_launch_check: OK" TIMEOUT 300)
endforeach()

# MG-2725 (R8-452, extends MG-832): critique rounds show what they changed (ac01), uncertain calls are checked against
# stored proof (ac02), a mute during a blocked provider send commits at once (ac03).
mg_test_program(mg_core_tests cancel_aftermath_check core_standalone/cancel_aftermath_check.cpp)
target_link_libraries(cancel_aftermath_check PRIVATE mg_core)
mg_apply_flags(cancel_aftermath_check)
foreach(_part ac01 ac02 ac03)
    add_test(NAME backlog.r8_452.${_part} COMMAND mg_core_tests cancel_aftermath_check ${_part})
    set_tests_properties(backlog.r8_452.${_part} PROPERTIES PASS_REGULAR_EXPRESSION "cancel_aftermath_check: OK" TIMEOUT 300)
endforeach()
# ac03 measures commit times: no parallel load on the same run.
set_tests_properties(backlog.r8_452.ac03 PROPERTIES RUN_SERIAL TRUE)

# MG-2570 (R8-297, extends MG-559): the plan request never resends a failed provider call (6 failure kinds, 1 call
# each); the bounded repair of an invalid reply stays (planted pre-change loop refused).
mg_test_program(mg_core_tests mg2570_no_resend_check core_standalone/mg2570_no_resend_check.cpp)
target_link_libraries(mg2570_no_resend_check PRIVATE mg_core)
mg_apply_flags(mg2570_no_resend_check)
add_test(NAME backlog.r8_297.ac01 COMMAND mg_core_tests mg2570_no_resend_check)
set_tests_properties(backlog.r8_297.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2570_no_resend_check: OK" TIMEOUT 300)

# MG-2353 (R8-080, extends MG-176): a capped request without a positive max_tokens is refused before sending.
mg_test_program(mg_core_tests mg2353_max_tokens_cap_check core_standalone/mg2353_max_tokens_cap_check.cpp)
target_link_libraries(mg2353_max_tokens_cap_check PRIVATE mg_core)
mg_apply_flags(mg2353_max_tokens_cap_check)
add_test(NAME backlog.r8_080.ac01 COMMAND mg_core_tests mg2353_max_tokens_cap_check)
set_tests_properties(backlog.r8_080.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2353_max_tokens_cap_check: OK" TIMEOUT 300)

# MG-4969: an answer of a model without a price, or without a name, keeps the worst case booked (session and song).
mg_test_program(mg_core_tests unknown_model_price_check ai/budget/unknown_model_price_check.cpp)
target_link_libraries(unknown_model_price_check PRIVATE mg_core)
mg_apply_flags(unknown_model_price_check)
add_test(NAME backlog.mg_4969.unknown_price COMMAND mg_core_tests unknown_model_price_check)
set_tests_properties(backlog.mg_4969.unknown_price PROPERTIES PASS_REGULAR_EXPRESSION "unknown_model_price_check: OK" TIMEOUT 300)

# MG-4735: several providers draw on one count and never pass a limit together, also at the same time.
mg_test_program(mg_core_tests shared_spend_count_check core_standalone/shared_spend_count_check.cpp)
target_link_libraries(shared_spend_count_check PRIVATE mg_core)
mg_apply_flags(shared_spend_count_check)
foreach(_part threads held booked batch said)
    add_test(NAME core.mg_4735_shared_count.${_part} COMMAND mg_core_tests shared_spend_count_check ${_part})
    set_tests_properties(core.mg_4735_shared_count.${_part} PROPERTIES PASS_REGULAR_EXPRESSION "shared_spend_count_check: OK" TIMEOUT 300)
endforeach()
# MG-4650 (outside reading of 12-28): a song open read-only is never sent to a paid model (finding 1, with finding 8's path rule);
# Start a new count starts the window's whole count again, finished test batches included (finding 3).
foreach(_part read_only new_count_batches)
    add_test(NAME backlog.mg_4650.core_${_part} COMMAND mg_core_tests shared_spend_count_check ${_part})
    set_tests_properties(backlog.mg_4650.core_${_part} PROPERTIES PASS_REGULAR_EXPRESSION "shared_spend_count_check: OK" TIMEOUT 300)
endforeach()

# MG-2380 (R8-107, extends MG-220): output headroom for the request preview; the context summary's schema and version.
mg_test_program(mg_core_tests mg2380_output_headroom_check core_standalone/mg2380_output_headroom_check.cpp)
target_link_libraries(mg2380_output_headroom_check PRIVATE mg_core)
mg_apply_flags(mg2380_output_headroom_check)
add_test(NAME backlog.r8_107.ac01 COMMAND mg_core_tests mg2380_output_headroom_check headroom)
set_tests_properties(backlog.r8_107.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2380_output_headroom_check: OK \\(headroom" TIMEOUT 300)
add_test(NAME backlog.r8_107.ac02 COMMAND mg_core_tests mg2380_output_headroom_check schema)
set_tests_properties(backlog.r8_107.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2380_output_headroom_check: OK \\(schema" TIMEOUT 300)

# MG-2520 (R8-247, extends MG-463): three-way cost attribution and the cost per completed attempt.
mg_test_program(mg_core_tests mg2520_cost_attribution_check core_standalone/mg2520_cost_attribution_check.cpp)
target_link_libraries(mg2520_cost_attribution_check PRIVATE mg_core)
mg_apply_flags(mg2520_cost_attribution_check)
add_test(NAME backlog.r8_247.ac01 COMMAND mg_core_tests mg2520_cost_attribution_check attribution)
set_tests_properties(backlog.r8_247.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2520_cost_attribution_check: OK \\(attribution" TIMEOUT 300)
add_test(NAME backlog.r8_247.ac02 COMMAND mg_core_tests mg2520_cost_attribution_check denominator)
set_tests_properties(backlog.r8_247.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2520_cost_attribution_check: OK \\(denominator" TIMEOUT 300)

# MG-2451 (R8-178, extends MG-341): one test per persisted state after a reopen, no automatic resend (ac02_*), the
# restored connection keeps naming the uncertain request (ac03) and a second retry names its child (ac01)
# (specs/2451-mg-2451-extends-mg-341-in-flight-uncertainty-privacy-provider-consen).
mg_test_program(mg_core_tests inflight_states_check core_standalone/inflight_states_check.cpp)
target_link_libraries(inflight_states_check PRIVATE mg_core)
mg_apply_flags(inflight_states_check)
add_test(NAME backlog.r8_178.ac01 COMMAND mg_core_tests inflight_states_check ac01)
add_test(NAME backlog.r8_178.ac02_never_sent COMMAND mg_core_tests inflight_states_check never_sent)
add_test(NAME backlog.r8_178.ac02_unknown COMMAND mg_core_tests inflight_states_check unknown)
add_test(NAME backlog.r8_178.ac02_incomplete COMMAND mg_core_tests inflight_states_check incomplete)
add_test(NAME backlog.r8_178.ac03 COMMAND mg_core_tests inflight_states_check ac03)
set_tests_properties(backlog.r8_178.ac01 backlog.r8_178.ac02_never_sent backlog.r8_178.ac02_unknown backlog.r8_178.ac02_incomplete
                     backlog.r8_178.ac03 PROPERTIES PASS_REGULAR_EXPRESSION "inflight_states_check: OK" TIMEOUT 300)

# MG-3308 (full-review residual near MG-483): what every importer does with a stored provider profile reference - the
# 7 x 3 reader matrix and the no-substitution oracle with a planted resolver
# (specs/3308-mg-3308-full-review-residual-mg-483). The archive round trip is registered in tests/core/CMakeLists.txt.
mg_test_program(mg_core_tests provider_reference_import_check core_standalone/provider_reference_import_check.cpp)
target_link_libraries(provider_reference_import_check PRIVATE mg_core)
mg_apply_flags(provider_reference_import_check)
add_test(NAME core.provider_reference_import_matrix COMMAND mg_core_tests provider_reference_import_check matrix)
set_tests_properties(core.provider_reference_import_matrix PROPERTIES PASS_REGULAR_EXPRESSION "provider_reference_import_check: OK matrix" TIMEOUT 300)
add_test(NAME core.provider_reference_import_resolve COMMAND mg_core_tests provider_reference_import_check resolve)
set_tests_properties(core.provider_reference_import_resolve PROPERTIES PASS_REGULAR_EXPRESSION "provider_reference_import_check: OK resolve" TIMEOUT 300)

# MG-2322 (extends MG-106) backlog.r8_049.ac01: the model support record (declared, assumed, observed, conflict,
# unknown) in the session audit and the reproducibility manifest; mock calls observe nothing; capability fingerprints
# and manifests without a recorded call unchanged; a planted manifest without the record is rejected.
mg_test_program(mg_core_tests model_support_check core_standalone/model_support_check.cpp)
target_link_libraries(model_support_check PRIVATE mg_core)
mg_apply_flags(model_support_check)
add_test(NAME backlog.r8_049.ac01 COMMAND mg_core_tests model_support_check "${PROJECT_SOURCE_DIR}/src/ai/provider/model_support.cpp")
set_tests_properties(backlog.r8_049.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "model_support_check: OK" TIMEOUT 300)

# MG-2534 (extends MG-489) backlog.r8_261.ac01..ac06: a rejected model answer leaves the song untouched (route table and
# two unoffered-tool layers, fingerprint after refusals, critique-only role policy, no partial apply, correction offer,
# bounded repair with isolation). Scripted mocks and an in-memory workspace only.
mg_test_program(mg_core_tests response_containment_check core_standalone/response_containment_check.cpp)
target_link_libraries(response_containment_check PRIVATE mg_core)
mg_apply_flags(response_containment_check)
add_test(NAME backlog.r8_261.ac01 COMMAND mg_core_tests response_containment_check ac01 "${PROJECT_SOURCE_DIR}")
# One line per test, with its name written out: the privacy guide names these tests, and docs.guide_privacy_security looks
# for the written name.
add_test(NAME backlog.r8_261.ac02 COMMAND mg_core_tests response_containment_check ac02)
add_test(NAME backlog.r8_261.ac03 COMMAND mg_core_tests response_containment_check ac03)
add_test(NAME backlog.r8_261.ac04 COMMAND mg_core_tests response_containment_check ac04)
add_test(NAME backlog.r8_261.ac05 COMMAND mg_core_tests response_containment_check ac05)
add_test(NAME backlog.r8_261.ac06 COMMAND mg_core_tests response_containment_check ac06)
foreach(_mg2534_case ac01 ac02 ac03 ac04 ac05 ac06)
    set_tests_properties(backlog.r8_261.${_mg2534_case} PROPERTIES PASS_REGULAR_EXPRESSION "response_containment_check: OK" TIMEOUT 300)
endforeach()

# MG-2422 (extends MG-292) backlog.r8_149.ac01 and ac01_planted: the offline journey by keyboard and screen reader (table
# and check over the IA catalogue); the planted MG-292-era catalogue entry and broken journeys fail with their codes.
mg_test_program(mg_core_tests offline_journey_check core_standalone/offline_journey_check.cpp)
target_link_libraries(offline_journey_check PRIVATE mg_core)
mg_apply_flags(offline_journey_check)
add_test(NAME backlog.r8_149.ac01 COMMAND mg_core_tests offline_journey_check journey)
add_test(NAME backlog.r8_149.ac01_planted COMMAND mg_core_tests offline_journey_check planted
         "${PROJECT_SOURCE_DIR}/tests/resources/offline_journey/mg292-catalogue-entry.json")
set_tests_properties(backlog.r8_149.ac01 backlog.r8_149.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "offline_journey_check: OK" TIMEOUT 300)

# MG-2648 (extends MG-678) backlog.r8_375.ac01..ac04: step allowance and wait bound in the plan precheck, late cancels,
# the section-order finding, the scope statements and stop counts per call class. Mock provider, fake clock, 0 USD.
mg_test_program(mg_core_tests budget_form_ext_check ai/budget/budget_form_ext_check.cpp)
target_link_libraries(budget_form_ext_check PRIVATE mg_core)
mg_apply_flags(budget_form_ext_check)
foreach(_mg2648_case ac01 ac02 ac03 ac04)
    add_test(NAME backlog.r8_375.${_mg2648_case} COMMAND mg_core_tests budget_form_ext_check ${_mg2648_case})
    set_tests_properties(backlog.r8_375.${_mg2648_case} PROPERTIES PASS_REGULAR_EXPRESSION "budget_form_ext_check: OK" TIMEOUT 300)
endforeach()
# MG-4128: the song's recorded provider notice (none, set_up, missing, recorded, unreadable) and AC-5, no key-like text
# from a stored kind, id or origin in any refusal or notice (specs/4128-mg-4128-song-names-missing-provider).
mg_test_program(mg_core_tests song_provider_notice_check core_standalone/song_provider_notice_check.cpp)
target_link_libraries(song_provider_notice_check PRIVATE mg_core)
mg_apply_flags(song_provider_notice_check)
add_test(NAME backlog.mg_4128.ac05_no_key_like_text COMMAND mg_core_tests song_provider_notice_check)
set_tests_properties(backlog.mg_4128.ac05_no_key_like_text PROPERTIES PASS_REGULAR_EXPRESSION "song_provider_notice_check: OK" TIMEOUT 300)
# MG-1349 (CAP-0063): every critic and critique schema a send path hands to a provider is inside the provider's schema
# limits; planted defects name the schema and path; the step-skipped run gives no finding
# (specs/1349-mg-1349-privacy-provider-critique-report-system-persist). Builds requests and tools only, sends nothing.
mg_test_program(mg_core_tests critic_schema_limit_check core_standalone/critic_schema_limit_check.cpp)
target_link_libraries(critic_schema_limit_check PRIVATE mg_core)
mg_apply_flags(critic_schema_limit_check)
add_test(NAME backlog.cap_0063.ac01_keep_critic_schema_within_provider_l COMMAND mg_core_tests critic_schema_limit_check)
set_tests_properties(backlog.cap_0063.ac01_keep_critic_schema_within_provider_l PROPERTIES PASS_REGULAR_EXPRESSION "critic_schema_limit_check: OK" TIMEOUT 300)
# MG-1299 (CAP-0013): a length stop with no answer is stored failed with its reason and stop facts; Retry sends it again
# only on the person's click (zero sends between, one after); the planted delayed automatic retry is detected
# (specs/1299-mg-1299-privacy-provider-proposal-review-musician-present). Counting scripted mock, scripted clock, 0 USD.
mg_test_program(mg_core_tests length_stop_retry_check core_standalone/length_stop_retry_check.cpp)
target_link_libraries(length_stop_retry_check PRIVATE mg_core)
mg_apply_flags(length_stop_retry_check)
add_test(NAME backlog.cap_0013.ac01_length_stop_retry_on_click COMMAND mg_core_tests length_stop_retry_check)
set_tests_properties(backlog.cap_0013.ac01_length_stop_retry_on_click PROPERTIES PASS_REGULAR_EXPRESSION "length_stop_retry_check: OK" TIMEOUT 300)

# MG-1355 (CAP-0069 AC-1): `studio lab propose-fuzz`, one propose-change safety rate over the MCP song.propose route and
# the in-app song_propose_change route; mode all = the shipped run (both routes 1.0, 0 bypasses, deterministic), then the
# planted in-app runner that skips argument validation (caught as bypasses). Scripted mocks only, 0 USD.
mg_test_program(mg_core_tests lab_propose_fuzz_check core_standalone/lab_propose_fuzz_check.cpp)
target_link_libraries(lab_propose_fuzz_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(lab_propose_fuzz_check)
add_test(NAME backlog.cap_0069.ac01_fuzz_propose_change_app_path COMMAND mg_core_tests lab_propose_fuzz_check all)
set_tests_properties(backlog.cap_0069.ac01_fuzz_propose_change_app_path PROPERTIES
                     PASS_REGULAR_EXPRESSION "lab_propose_fuzz_check: OK all" TIMEOUT 900)
if(TARGET midigenesis_ws)
    add_test(NAME cli.lab_propose_fuzz COMMAND midigenesis_ws studio lab propose-fuzz --count 50 --json)
    set_tests_properties(cli.lab_propose_fuzz PROPERTIES PASS_REGULAR_EXPRESSION "\"outcome\": *\"safe\"" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1378 (CAP-0092 AC-1): `factory song-usage`, per-song reported tokens with each value's origin; an unreported attempt is
# missing, never 0; reasoning only from a reported breakdown, which the runner writes as usage.reasoning_tokens
# (specs/1378-mg-1378-privacy-provider-spend-ledger-system-present). Planted run folders and a planted route; nothing is sent.
mg_test_program(mg_core_tests factory_song_usage_check core_standalone/factory_song_usage_check.cpp)
target_link_libraries(factory_song_usage_check PRIVATE mg_core)
mg_apply_flags(factory_song_usage_check)
add_test(NAME backlog.cap_0092.ac01_per_song_reported_tokens_tagged COMMAND mg_core_tests factory_song_usage_check)
set_tests_properties(backlog.cap_0092.ac01_per_song_reported_tokens_tagged PROPERTIES
                     PASS_REGULAR_EXPRESSION "factory_song_usage_check: OK" TIMEOUT 300)

# MG-1376 (CAP-0090 AC-1): the cost per accepted song of a factory run, with retries, discards and fallbacks; planted run
# folders with hand-computed figures, read only, nothing is sent (specs/1376-mg-1376-privacy-provider-spend-ledger-system-measure).
mg_test_program(mg_core_tests factory_accepted_cost_check core_standalone/factory_accepted_cost_check.cpp)
target_link_libraries(factory_accepted_cost_check PRIVATE mg_core)
mg_apply_flags(factory_accepted_cost_check)
add_test(NAME backlog.cap_0090.ac01_measure_retrie_accepted_song_cost COMMAND mg_core_tests factory_accepted_cost_check)
set_tests_properties(backlog.cap_0090.ac01_measure_retrie_accepted_song_cost PROPERTIES
                     PASS_REGULAR_EXPRESSION "factory_accepted_cost_check: OK" TIMEOUT 300)

# MG-4019 (CAP-0052 AC-2): the cost per attempted and per accepted song of a factory run, the times, the routes and what became of
# every planned song; planted run folders, read only, nothing is sent (specs/4019-mg-4019-factory-song-cost).
mg_test_program(mg_core_tests factory_song_cost_check core_standalone/factory_song_cost_check.cpp)
target_link_libraries(factory_song_cost_check PRIVATE mg_core)
mg_apply_flags(factory_song_cost_check)
add_test(NAME backlog.cap_0052.ac02_show_cost_valid_output COMMAND mg_core_tests factory_song_cost_check)
set_tests_properties(backlog.cap_0052.ac02_show_cost_valid_output PROPERTIES
                     PASS_REGULAR_EXPRESSION "factory_song_cost_check: OK" TIMEOUT 300)

# MG-1333 (CAP-0047 AC-1): `factory endcheck`, the end check of a finished block: options, attempts, model pin and artifact
# hashes, each from the files; planted faults each caught by their own check; hash-only, writes nothing
# (specs/1333-mg-1333-privacy-provider-song-workspace-operator-create). Mock blocks only; nothing is sent.
mg_test_program(mg_core_tests factory_endcheck_check core_standalone/factory_endcheck_check.cpp)
target_link_libraries(factory_endcheck_check PRIVATE mg_core)
mg_apply_flags(factory_endcheck_check)
add_test(NAME backlog.cap_0047.ac01_automate_paid_block_end_check COMMAND mg_core_tests factory_endcheck_check)
set_tests_properties(backlog.cap_0047.ac01_automate_paid_block_end_check PROPERTIES
                     PASS_REGULAR_EXPRESSION "factory_endcheck_check: OK" TIMEOUT 300)

# MG-1337 part 1 (CAP-0051): one cost record per paid request (mg.spend_record/1) with exact micro-USD amounts and honest
# origin labels, and usage per attempted task (specs/1337-mg-1337-privacy-provider-spend-ledger-operator-persist). Mock
# providers and planted usage only; nothing is sent. ac02 and ac05 belong to part 2.
mg_test_program(mg_core_tests spend_record_check core_standalone/spend_record_check.cpp)
target_link_libraries(spend_record_check PRIVATE mg_core)
mg_apply_flags(spend_record_check)
add_test(NAME backlog.cap_0051.ac01_usage_per_attempted_task COMMAND mg_core_tests spend_record_check ac01)
set_tests_properties(backlog.cap_0051.ac01_usage_per_attempted_task PROPERTIES PASS_REGULAR_EXPRESSION "spend_record_check ac01: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0051.ac03_integer_micro_usd_round_trip COMMAND mg_core_tests spend_record_check ac03)
set_tests_properties(backlog.cap_0051.ac03_integer_micro_usd_round_trip PROPERTIES PASS_REGULAR_EXPRESSION "spend_record_check ac03: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0051.ac04_cache_write_read_separate COMMAND mg_core_tests spend_record_check ac04)
set_tests_properties(backlog.cap_0051.ac04_cache_write_read_separate PROPERTIES PASS_REGULAR_EXPRESSION "spend_record_check ac04: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0051.ac06_uncached_reference_invariant COMMAND mg_core_tests spend_record_check ac06)
set_tests_properties(backlog.cap_0051.ac06_uncached_reference_invariant PROPERTIES PASS_REGULAR_EXPRESSION "spend_record_check ac06: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0051.ac07_per_task_denominator COMMAND mg_core_tests spend_record_check ac07)
set_tests_properties(backlog.cap_0051.ac07_per_task_denominator PROPERTIES PASS_REGULAR_EXPRESSION "spend_record_check ac07: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0051.ac08_reported_label_only_endpoint COMMAND mg_core_tests spend_record_check ac08)
set_tests_properties(backlog.cap_0051.ac08_reported_label_only_endpoint PROPERTIES PASS_REGULAR_EXPRESSION "spend_record_check ac08: OK" TIMEOUT 300)

# MG-1377 (CAP-0091, storage part): one open carry-over is stored with the announced credit_exhausted rollover after a
# confirmed unprocessed credit refusal, at most one per request identity (ac01); uncertain and unconfirmed refusals store
# none (ac02); whole micro-USD amounts and unchanged bytes of a ledger without carry-overs (ac03)
# (specs/1377-mg-1377-privacy-provider-spend-ledger-system-persist).
mg_test_program(mg_core_tests keyring_carryover_check "${CMAKE_CURRENT_SOURCE_DIR}/ai/multikey/keyring_carryover_check.cpp")
target_link_libraries(keyring_carryover_check PRIVATE mg_core)
mg_apply_flags(keyring_carryover_check)
add_test(NAME backlog.cap_0091.ac01_credit_refusal_one_subsequent_key
         COMMAND mg_core_tests keyring_carryover_check ac01 "${CMAKE_CURRENT_BINARY_DIR}/keyring_carryover/ac01")
add_test(NAME backlog.cap_0091.ac02_timeout_never_replays
         COMMAND mg_core_tests keyring_carryover_check ac02 "${CMAKE_CURRENT_BINARY_DIR}/keyring_carryover/ac02")
add_test(NAME backlog.cap_0091.ac03_integer_accounting_matches
         COMMAND mg_core_tests keyring_carryover_check ac03 "${CMAKE_CURRENT_BINARY_DIR}/keyring_carryover/ac03")
set_tests_properties(backlog.cap_0091.ac01_credit_refusal_one_subsequent_key PROPERTIES
                     PASS_REGULAR_EXPRESSION "keyring_carryover_check: OK ac01" TIMEOUT 300)
set_tests_properties(backlog.cap_0091.ac02_timeout_never_replays PROPERTIES
                     PASS_REGULAR_EXPRESSION "keyring_carryover_check: OK ac02" TIMEOUT 300)
set_tests_properties(backlog.cap_0091.ac03_integer_accounting_matches PROPERTIES
                     PASS_REGULAR_EXPRESSION "keyring_carryover_check: OK ac03" TIMEOUT 300)

# MG-1355 (SC-004): the shipped probe, watched from outside: no connection, no listener and no second program; the watcher
# itself is proven on a planted command that does start a program.
if(TARGET midigenesis_ws AND TARGET mg_repo_check)
    add_test(NAME backlog.cap_0069.sc004_propose_fuzz_offline
             COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DWS=$<TARGET_FILE:midigenesis_ws>"
                     "-DROOT=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_LIST_DIR}/core_standalone/lab_propose_fuzz_offline.cmake")
    set_tests_properties(backlog.cap_0069.sc004_propose_fuzz_offline PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1315 (CAP-0029 AC-1): a song opened from a synchronised folder or a network share is warned about once per song per
# studio session, naming File > Export Portable Archive...; the place is judged by the new-song location check's rules.
mg_test_program(mg_core_tests synced_open_notice_check core_standalone/synced_open_notice_check.cpp)
target_link_libraries(synced_open_notice_check PRIVATE mg_core)
mg_apply_flags(synced_open_notice_check)
add_test(NAME backlog.cap_0029.ac01_warn_project_synced_cloud_folder COMMAND mg_core_tests synced_open_notice_check)
set_tests_properties(backlog.cap_0029.ac01_warn_project_synced_cloud_folder PROPERTIES
    PASS_REGULAR_EXPRESSION "synced_open_notice_check: OK" TIMEOUT 300)

# MG-1320 (CAP-0034): the register of every consent entry point (tests/resources/privacy/consent-entry-points.json). ac01
# scans src/ and validates it, ac02 runs planted register defects, ac03 the review rules. Reads only the repository.
mg_test_program(mg_core_tests consent_entry_points_check core_standalone/consent_entry_points_check.cpp)
target_link_libraries(consent_entry_points_check PRIVATE mg_core)
mg_apply_flags(consent_entry_points_check)
foreach(_mg1320 ac01_enumerate_consent_flows ac02_plant_preselected_consent ac03_independent_review_recorded)
    string(SUBSTRING "${_mg1320}" 0 4 _mg1320_mode)
    add_test(NAME backlog.cap_0034.${_mg1320} COMMAND mg_core_tests consent_entry_points_check ${_mg1320_mode} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(backlog.cap_0034.${_mg1320} PROPERTIES PASS_REGULAR_EXPRESSION "consent_entry_points_check: OK" TIMEOUT 300)
endforeach()

# MG-1314 (CAP-0028, AC-1): billed spend shown apart from booked worst-case reservations in every spend display.
mg_test_program(mg_core_tests spend_split_check core_standalone/spend_split_check.cpp)
target_link_libraries(spend_split_check PRIVATE mg_core)
mg_apply_flags(spend_split_check)
add_test(NAME backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser COMMAND mg_core_tests spend_split_check)
set_tests_properties(backlog.cap_0028.ac01_show_billed_spend_apart_booked_reser PROPERTIES
                     PASS_REGULAR_EXPRESSION "spend_split_check: OK" TIMEOUT 300)

# MG-1375 (CAP-0089): spend guards. AC-1 the tool loop's input-growth multiple; AC-2 the declared-scope rule against a
# planted count-only comparator (the program of core.r6_declared_scope, tests/workspace/CMakeLists.txt); AC-3 the estimate
# overrun report.
mg_test_program(mg_core_tests spend_guards_check core_standalone/spend_guards_check.cpp)
target_link_libraries(spend_guards_check PRIVATE mg_core)
mg_apply_flags(spend_guards_check)
add_test(NAME backlog.cap_0089.ac01_cap_cumulative_input_growth_tool_loo COMMAND mg_core_tests spend_guards_check growth)
set_tests_properties(backlog.cap_0089.ac01_cap_cumulative_input_growth_tool_loo PROPERTIES PASS_REGULAR_EXPRESSION "spend_guards_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0089.ac02_check_material_outside_request_prese COMMAND mg_core_tests r6_declared_scope_check planted-count)
set_tests_properties(backlog.cap_0089.ac02_check_material_outside_request_prese PROPERTIES
                     PASS_REGULAR_EXPRESSION "refused it[\r\n]+r6_declared_scope_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0089.ac03_check_preflight_token_estimate_again COMMAND mg_core_tests spend_guards_check overruns)
set_tests_properties(backlog.cap_0089.ac03_check_preflight_token_estimate_again PROPERTIES PASS_REGULAR_EXPRESSION "spend_guards_check: OK" TIMEOUT 300)
