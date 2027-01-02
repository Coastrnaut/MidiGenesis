# Per-area test list: workspace (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-202+: Qt-free orchestration check (composition state and roles), built and run in every preset.
mg_test_program(mg_core_tests orchestration_core_check core_standalone/orchestration_check.cpp)
target_link_libraries(orchestration_core_check PRIVATE mg_core)
mg_apply_flags(orchestration_core_check)
add_test(NAME core.orchestration_standalone COMMAND mg_core_tests orchestration_core_check)
set_tests_properties(core.orchestration_standalone PROPERTIES PASS_REGULAR_EXPRESSION "orchestration_check: OK")

# MG-293: Qt-free composer workbench check (plan storage, offline proposals, preview, approval gate), every preset.
mg_test_program(mg_core_tests composer_workbench_core_check core_standalone/composer_workbench_check.cpp)
target_link_libraries(composer_workbench_core_check PRIVATE mg_core)
mg_apply_flags(composer_workbench_core_check)
add_test(NAME core.composer_workbench_standalone COMMAND mg_core_tests composer_workbench_core_check)
set_tests_properties(core.composer_workbench_standalone PROPERTIES PASS_REGULAR_EXPRESSION "composer_workbench_check: OK")

# MG-318: Qt-free workspace identity check (typed v7 IDs, monotonic concurrent minting, UTC time, export/import), every preset.
mg_test_program(mg_core_tests workspace_identity_core_check core_standalone/workspace_identity_check.cpp)
target_link_libraries(workspace_identity_core_check PRIVATE mg_core)
mg_apply_flags(workspace_identity_core_check)
add_test(NAME core.workspace_identity_standalone COMMAND mg_core_tests workspace_identity_core_check)
set_tests_properties(core.workspace_identity_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_identity_check: OK")

# MG-319: Qt-free workspace schema check (embedded DDL validator, negative DDL, migration planning, pin), every preset.
mg_test_program(mg_core_tests workspace_schema_core_check core_standalone/workspace_schema_check.cpp)
target_link_libraries(workspace_schema_core_check PRIVATE mg_core)
mg_apply_flags(workspace_schema_core_check)
add_test(NAME core.workspace_schema_standalone COMMAND mg_core_tests workspace_schema_core_check)
set_tests_properties(core.workspace_schema_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_schema_check: OK")

# MG-320: Qt-free canonical revision envelope check (canonical bytes, golden hash, invariants, no recompilation), every preset.
mg_test_program(mg_core_tests workspace_envelope_core_check core_standalone/workspace_envelope_check.cpp)
target_link_libraries(workspace_envelope_core_check PRIVATE mg_core)
mg_apply_flags(workspace_envelope_core_check)
add_test(NAME core.workspace_envelope_standalone COMMAND mg_core_tests workspace_envelope_core_check)
set_tests_properties(core.workspace_envelope_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_envelope_check: OK")

# MG-1638 (CAP-0229 AC-3): a broken draft reopens as a labelled draft; the song heard is the accepted version (Qt-free, every preset).
mg_test_program(mg_core_tests broken_draft_reopen_check core_standalone/broken_draft_reopen_check.cpp)
target_link_libraries(broken_draft_reopen_check PRIVATE mg_core)
mg_apply_flags(broken_draft_reopen_check)
add_test(NAME backlog.cap_0229.ac03_broken_draft_reopens_as_draft COMMAND mg_core_tests broken_draft_reopen_check)
set_tests_properties(backlog.cap_0229.ac03_broken_draft_reopens_as_draft PROPERTIES PASS_REGULAR_EXPRESSION "broken_draft_reopen_check: OK" TIMEOUT 300)

# MG-1624 (CAP-0225 AC-6): a one-version export says what stays only in the song workspace (Qt-free, every preset). The command
# lines are checked by workspace.rescue_procedure, the studio window by the gui test mg1624_window_note.
mg_test_program(mg_core_tests rescue_note_check core_standalone/rescue_note_check.cpp)
target_link_libraries(rescue_note_check PRIVATE mg_core)
mg_apply_flags(rescue_note_check)
add_test(NAME backlog.cap_0225.ac06_rescue_warns_what_is_lost COMMAND mg_core_tests rescue_note_check)
set_tests_properties(backlog.cap_0225.ac06_rescue_warns_what_is_lost PROPERTIES PASS_REGULAR_EXPRESSION "rescue_note_check: OK" TIMEOUT 300)

# MG-4053: every way of applying music follows the studio edit's plan rule (Qt-free, every preset).
mg_test_program(mg_core_tests mg4053_apply_rule_check core_standalone/mg4053_apply_rule_check.cpp)
target_link_libraries(mg4053_apply_rule_check PRIVATE mg_core)
mg_apply_flags(mg4053_apply_rule_check)
add_test(NAME backlog.mg4053.ac03_apply_rule_core COMMAND mg_core_tests mg4053_apply_rule_check)
set_tests_properties(backlog.mg4053.ac03_apply_rule_core PROPERTIES PASS_REGULAR_EXPRESSION "mg4053_apply_rule ac03: OK" TIMEOUT 300)

# MG-4112: a merge compares each side's plan by the plan itself (attached or detached does not count); real plan changes
# stay one plan question with keep_current only (Qt-free, every preset).
mg_test_program(mg_core_tests mg4112_plan_conflict_check core_standalone/mg4112_plan_conflict_check.cpp)
target_link_libraries(mg4112_plan_conflict_check PRIVATE mg_core)
mg_apply_flags(mg4112_plan_conflict_check)
add_test(NAME backlog.mg4112.ac02_plan_conflict_core COMMAND mg_core_tests mg4112_plan_conflict_check)
set_tests_properties(backlog.mg4112.ac02_plan_conflict_core PROPERTIES PASS_REGULAR_EXPRESSION "mg4112_plan_conflict ac02: OK" TIMEOUT 300)
# MG-4112: merges on a song with a plan and locked bars, for a compiled plan and for one a project file brought along.
mg_test_program(mg_core_tests mg4112_locked_bars_merge_check core_standalone/mg4112_locked_bars_merge_check.cpp)
target_link_libraries(mg4112_locked_bars_merge_check PRIVATE mg_core)
mg_apply_flags(mg4112_locked_bars_merge_check)
add_test(NAME backlog.mg4112.locked_bars_merge_core COMMAND mg_core_tests mg4112_locked_bars_merge_check)
set_tests_properties(backlog.mg4112.locked_bars_merge_core PROPERTIES PASS_REGULAR_EXPRESSION "mg4112_locked_bars_merge: OK" TIMEOUT 300)

# MG-321: Qt-free content-addressed blob layer check (dedupe, verified reads, corruption, no hash authorization), every preset.
mg_test_program(mg_core_tests workspace_blob_core_check core_standalone/workspace_blob_check.cpp)
target_link_libraries(workspace_blob_core_check PRIVATE mg_core)
mg_apply_flags(workspace_blob_core_check)
add_test(NAME core.workspace_blob_standalone COMMAND mg_core_tests workspace_blob_core_check)
set_tests_properties(core.workspace_blob_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_blob_check: OK")

# MG-322: Qt-free workspace service check (compare-and-commit, locks, permissions, branches, history, checkpoints,
# shared command contract through cli/gui/mcp bindings), every preset.
mg_test_program(mg_core_tests workspace_service_core_check core_standalone/workspace_service_check.cpp)
target_link_libraries(workspace_service_core_check PRIVATE mg_core)
mg_apply_flags(workspace_service_core_check)
add_test(NAME core.workspace_service_standalone COMMAND mg_core_tests workspace_service_core_check)
set_tests_properties(core.workspace_service_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_service_check: OK")

# MG-2435 (R8-162): restore from a checkpoint record; exact stale and lock refusals of every entry; snapshots that no adapter changes.
mg_test_program(mg_core_tests workspace_service_residual_check core_standalone/workspace_service_residual_check.cpp)
target_link_libraries(workspace_service_residual_check PRIVATE mg_core)
mg_apply_flags(workspace_service_residual_check)
foreach(_residual IN ITEMS "ac01_checkpoint_restore;restore" "ac02_stale_locks_immutable;refusals")
  list(GET _residual 0 _residual_name)
  list(GET _residual 1 _residual_mode)
  add_test(NAME backlog.r8_162.${_residual_name} COMMAND mg_core_tests workspace_service_residual_check ${_residual_mode})
  set_tests_properties(backlog.r8_162.${_residual_name} PROPERTIES PASS_REGULAR_EXPRESSION "workspace_service_residual_check: OK ${_residual_mode}" TIMEOUT 300)
endforeach()

# MG-1226: Qt-free check that a command-line lock clear records its real driver (person, script, agent session) and that a
# commit clearing a lock and editing the unlocked material is accepted only from a caller permitted to unlock.
mg_test_program(mg_core_tests workspace_lock_override_actor_check core_standalone/workspace_lock_override_actor_check.cpp)
target_link_libraries(workspace_lock_override_actor_check PRIVATE mg_core)
mg_apply_flags(workspace_lock_override_actor_check)
add_test(NAME core.workspace_lock_override_actor COMMAND mg_core_tests workspace_lock_override_actor_check)
set_tests_properties(core.workspace_lock_override_actor PROPERTIES PASS_REGULAR_EXPRESSION "workspace_lock_override_actor_check: OK")

# MG-1622 (CAP-0225 AC-4): an agent session's command line can't clear a lock, or go back to before it, without the override flag;
# with it the version names the agent session. The refusal with the flag is MG-4632.
mg_test_program(mg_core_tests agent_lock_guard_check core_standalone/agent_lock_guard_check.cpp)
target_link_libraries(agent_lock_guard_check PRIVATE mg_core)
mg_apply_flags(agent_lock_guard_check)
add_test(NAME backlog.cap_0225.ac04_agent_cannot_change_lock COMMAND mg_core_tests agent_lock_guard_check)
set_tests_properties(backlog.cap_0225.ac04_agent_cannot_change_lock PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "agent_lock_guard_check: OK")
# MG-4688: going back by the person never changes material locked at the head (Qt-free).
mg_test_program(mg_core_tests workspace_lock_going_back_check core_standalone/workspace_lock_going_back_check.cpp)
target_link_libraries(workspace_lock_going_back_check PRIVATE mg_core)
mg_apply_flags(workspace_lock_going_back_check)
add_test(NAME core.workspace_lock_going_back COMMAND mg_core_tests workspace_lock_going_back_check)
set_tests_properties(core.workspace_lock_going_back PROPERTIES PASS_REGULAR_EXPRESSION "workspace_lock_going_back_check: OK")
# MG-1236: Qt-free check that a compiled version records the model label and audit id of the exchange that wrote its plan.
mg_test_program(mg_core_tests workspace_plan_origin_check core_standalone/workspace_plan_origin_check.cpp)
target_link_libraries(workspace_plan_origin_check PRIVATE mg_core)
mg_apply_flags(workspace_plan_origin_check)
add_test(NAME core.workspace_plan_origin COMMAND mg_core_tests workspace_plan_origin_check)
set_tests_properties(core.workspace_plan_origin PROPERTIES PASS_REGULAR_EXPRESSION "workspace_plan_origin_check: OK")
# MG-3053: Qt-free check that a compile naming its source keeps the exact input, the identity and the event digest.
mg_test_program(mg_core_tests mg3053_compile_recall core_standalone/mg3053_compile_recall.cpp)
target_link_libraries(mg3053_compile_recall PRIVATE mg_core)
mg_apply_flags(mg3053_compile_recall)
add_test(NAME backlog.mg3053.ac01_compile_recall_stored COMMAND mg_core_tests mg3053_compile_recall)
set_tests_properties(backlog.mg3053.ac01_compile_recall_stored PROPERTIES PASS_REGULAR_EXPRESSION "mg3053_compile_recall ac01: OK")
# MG-1238: Qt-free check that a scoped proposal's context (chords, key, meter, form, read tracks) is checked against the head.
mg_test_program(mg_core_tests workspace_proposal_context_check core_standalone/workspace_proposal_context_check.cpp)
target_link_libraries(workspace_proposal_context_check PRIVATE mg_core)
mg_apply_flags(workspace_proposal_context_check)
add_test(NAME core.workspace_proposal_context COMMAND mg_core_tests workspace_proposal_context_check)
set_tests_properties(core.workspace_proposal_context PROPERTIES PASS_REGULAR_EXPRESSION "workspace_proposal_context_check: OK")
# MG-1239: Qt-free check of accepting a moved-head proposal only when its context is unchanged and the semantic check passes.
mg_test_program(mg_core_tests workspace_stale_accept_check core_standalone/workspace_stale_accept_check.cpp)
target_link_libraries(workspace_stale_accept_check PRIVATE mg_core)
mg_apply_flags(workspace_stale_accept_check)
add_test(NAME core.workspace_stale_accept COMMAND mg_core_tests workspace_stale_accept_check)
set_tests_properties(core.workspace_stale_accept PROPERTIES PASS_REGULAR_EXPRESSION "workspace_stale_accept_check: OK")

# MG-202 FR-006 (Round 5 fix): a locked section protects the notes, controller events and chords in its bar range on
# every track at commit (lock invariant, workspace service, cli/gui/mcp command contract, agent patches), every preset.
mg_test_program(mg_core_tests section_lock_notes_check core_standalone/section_lock_notes_check.cpp)
target_link_libraries(section_lock_notes_check PRIVATE mg_core)
mg_apply_flags(section_lock_notes_check)
add_test(NAME core.section_lock_notes COMMAND mg_core_tests section_lock_notes_check)
set_tests_properties(core.section_lock_notes PROPERTIES PASS_REGULAR_EXPRESSION "section_lock_notes_check: OK")
# MG-3561: locked bars are heard as before in the song workspace; the place of a section; songs without locks keep their
# versions and fingerprints (lockfree_versions, T020: its --list output is compared between builds before and after).
# MG-3931: lock_rule, the rule that classic songs share with song folders.
# MG-3351: a strict workspace request never changes a locked track's mute, solo, program or volume (protected_track_mix).
foreach(_check locked_bars_workspace section_place lockfree_versions lock_rule protected_track_mix)
    mg_test_program(mg_core_tests ${_check}_check core_standalone/${_check}_check.cpp)
    target_link_libraries(${_check}_check PRIVATE mg_core)
    mg_apply_flags(${_check}_check)
    add_test(NAME core.${_check} COMMAND mg_core_tests ${_check}_check)
    set_tests_properties(core.${_check} PROPERTIES PASS_REGULAR_EXPRESSION "${_check}_check: OK")
endforeach()
# MG-655 (R6-029): Qt-free note-level section locks on the commit and merge paths, and declared commit scope (every preset
# incl. core-only).
foreach(_r6 IN ITEMS section_lock_notes declared_scope)
    mg_test_program(mg_core_tests r6_${_r6}_check core_standalone/r6_${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_r6}_check)
    add_test(NAME core.r6_${_r6} COMMAND mg_core_tests r6_${_r6}_check)
    set_tests_properties(core.r6_${_r6} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_r6}_check: OK")
endforeach()
# MG-829 (R6-253, RP-178 F2-02): Qt-free track locks by track id: identity matching and refusal text with position,
# two tracks with the same name stay independent (workspace, canon fixture, SMF import, ambiguous lock edit), and songs
# without track ids keep every lock (ids in stored order on import, stored-order identification on open). Every preset.
foreach(_r6 IN ITEMS lock_by_track_id lock_duplicate_names lock_id_migration)
    mg_test_program(mg_core_tests r6_${_r6}_check r6/locks_identity/${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_r6}_check)
    add_test(NAME core.r6_${_r6} COMMAND mg_core_tests r6_${_r6}_check)
    set_tests_properties(core.r6_${_r6} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_r6}_check: OK")
endforeach()

# MG-324: Qt-free single writer queue check (ordered revisions under concurrency, non-blocking submission, lifecycle).
mg_test_program(mg_core_tests workspace_writer_core_check core_standalone/workspace_writer_check.cpp)
target_link_libraries(workspace_writer_core_check PRIVATE mg_core)
mg_apply_flags(workspace_writer_core_check)
add_test(NAME core.workspace_writer_standalone COMMAND mg_core_tests workspace_writer_core_check)
# Kept RUN_SERIAL: it fails when a submission takes 20 ms or more or the 5 ms heartbeat misses by 100 ms
# (workspace_writer_check.cpp), and other tests running beside it can starve its threads; it shares no files.
set_tests_properties(core.workspace_writer_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_writer_check: OK" RUN_SERIAL TRUE)

# MG-547: Qt-free bounded job scheduler and thread roles (bounds, refusal, priority, cancellation latency, shutdown).
mg_test_program(mg_core_tests jobs_core_check core_standalone/jobs_check.cpp)
target_link_libraries(jobs_core_check PRIVATE mg_core)
mg_apply_flags(jobs_core_check)
add_test(NAME core.jobs_standalone COMMAND mg_core_tests jobs_core_check)
# Kept RUN_SERIAL: it fails when refusing a job takes 50 ms or more (jobs_check.cpp, one sample, no retry), and other
# tests running beside it can starve its threads; it shares no files.
set_tests_properties(core.jobs_standalone PROPERTIES PASS_REGULAR_EXPRESSION "jobs_check: OK" RUN_SERIAL TRUE TIMEOUT 120)

# MG-548: Qt-free memory budget (caps, song-copy estimate, legacy undo history byte cap).
mg_test_program(mg_core_tests memory_budget_core_check core_standalone/memory_budget_check.cpp)
target_link_libraries(memory_budget_core_check PRIVATE mg_core)
mg_apply_flags(memory_budget_core_check)
add_test(NAME core.memory_budget_standalone COMMAND mg_core_tests memory_budget_core_check)
set_tests_properties(core.memory_budget_standalone PROPERTIES PASS_REGULAR_EXPRESSION "memory_budget_check: OK")

# MG-550: Qt-free open-phase model (order, texts, fractions, cancellable phases).
mg_test_program(mg_core_tests workspace_open_progress_check core_standalone/workspace_open_progress_check.cpp)
target_link_libraries(workspace_open_progress_check PRIVATE mg_core)
mg_apply_flags(workspace_open_progress_check)
add_test(NAME core.workspace_open_progress COMMAND mg_core_tests workspace_open_progress_check)
set_tests_properties(core.workspace_open_progress PROPERTIES PASS_REGULAR_EXPRESSION "workspace_open_progress_check: OK")

# MG-485: Qt-free provider budget ledger check (no overspend under concurrency, charging, recovery, decorator).
mg_test_program(mg_core_tests provider_budget_core_check core_standalone/provider_budget_check.cpp)
target_link_libraries(provider_budget_core_check PRIVATE mg_core)
mg_apply_flags(provider_budget_core_check)
add_test(NAME core.provider_budget_standalone COMMAND mg_core_tests provider_budget_core_check)
set_tests_properties(core.provider_budget_standalone PROPERTIES PASS_REGULAR_EXPRESSION "provider_budget_check: OK")

# MG-490: Qt-free provider audit persistence check (append, validation, result links, decorator, no text).
mg_test_program(mg_core_tests provider_audit_core_check core_standalone/provider_audit_check.cpp)
target_link_libraries(provider_audit_core_check PRIVATE mg_core)
mg_apply_flags(provider_audit_core_check)
add_test(NAME core.provider_audit_standalone COMMAND mg_core_tests provider_audit_core_check)
set_tests_properties(core.provider_audit_standalone PROPERTIES PASS_REGULAR_EXPRESSION "provider_audit_check: OK")

# MG-491: Qt-free transcript vault check (default off, no plaintext path, expiry, deletion; test-only cipher).
mg_test_program(mg_core_tests transcript_vault_core_check core_standalone/transcript_vault_check.cpp)
target_link_libraries(transcript_vault_core_check PRIVATE mg_core)
mg_apply_flags(transcript_vault_core_check)
add_test(NAME core.transcript_vault_standalone COMMAND mg_core_tests transcript_vault_core_check)
set_tests_properties(core.transcript_vault_standalone PROPERTIES PASS_REGULAR_EXPRESSION "transcript_vault_check: OK")

# MG-4207: Qt-free session record check (shared redaction builder, recorded hook, transcript keeping, accepted-score
# link, open-on-use ports; test-only cipher).
mg_test_program(mg_core_tests mg4207_session_record_check core_standalone/mg4207_session_record_check.cpp)
target_link_libraries(mg4207_session_record_check PRIVATE mg_core)
mg_apply_flags(mg4207_session_record_check)
add_test(NAME core.mg4207_session_record_standalone COMMAND mg_core_tests mg4207_session_record_check)
set_tests_properties(core.mg4207_session_record_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mg4207_session_record_check: OK")

# MG-493: Qt-free provider failover policy check (decision table, pause log, authorization, accounting).
mg_test_program(mg_core_tests failover_policy_core_check core_standalone/failover_policy_check.cpp)
target_link_libraries(failover_policy_core_check PRIVATE mg_core)
mg_apply_flags(failover_policy_core_check)
add_test(NAME core.failover_policy_standalone COMMAND mg_core_tests failover_policy_core_check)
set_tests_properties(core.failover_policy_standalone PROPERTIES PASS_REGULAR_EXPRESSION "failover_policy_check: OK")
# MG-1364 (CAP-0078 AC-5): the same decision table under the ledger's name: 429, 402, 529 and 500 never use another
# account (accountSwitchAllowed only for the 401/403 key failover).
add_test(NAME backlog.cap_0078.ac05_refuse_alternate_account_provider_fa COMMAND mg_core_tests failover_policy_core_check)
set_tests_properties(backlog.cap_0078.ac05_refuse_alternate_account_provider_fa PROPERTIES PASS_REGULAR_EXPRESSION "failover_policy_check: OK")

# MG-326: Qt-free read model check (immutable published views, stale render discard, publish after commit).
mg_test_program(mg_core_tests workspace_read_model_core_check core_standalone/workspace_read_model_check.cpp)
target_link_libraries(workspace_read_model_core_check PRIVATE mg_core)
mg_apply_flags(workspace_read_model_core_check)
add_test(NAME core.workspace_read_model_standalone COMMAND mg_core_tests workspace_read_model_core_check)
set_tests_properties(core.workspace_read_model_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_read_model_check: OK")

# MG-337: Qt-free durability policy check (mode classification, UNC detection, event payload, save tracker, writer-queue
# integration with an observed and a failing commit), every preset including core-only.
mg_test_program(mg_core_tests workspace_durability_core_check core_standalone/workspace_durability_check.cpp)
target_link_libraries(workspace_durability_core_check PRIVATE mg_core)
mg_apply_flags(workspace_durability_core_check)
add_test(NAME core.workspace_durability_standalone COMMAND mg_core_tests workspace_durability_core_check)
set_tests_properties(core.workspace_durability_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_durability_check: OK")

# MG-1309 (CAP-0023 AC-1): a song in a synced cloud folder has the warning sync_folder in its durability record (Qt-free, every
# preset; on real files: backlog.cap_0023.ac01_record in tests/qt/CMakeLists.txt).
mg_test_program(mg_core_tests sync_folder_record_check core_standalone/sync_folder_record_check.cpp)
target_link_libraries(sync_folder_record_check PRIVATE mg_core)
mg_apply_flags(sync_folder_record_check)
add_test(NAME backlog.cap_0023.ac01_warn_project_synced_cloud_folder COMMAND mg_core_tests sync_folder_record_check)
set_tests_properties(backlog.cap_0023.ac01_warn_project_synced_cloud_folder PROPERTIES PASS_REGULAR_EXPRESSION "sync_folder_record_check: OK" TIMEOUT 300)

# MG-338: Qt-free atomic revision commit check (decision trail, proposal rules, refusals store nothing), every preset.
mg_test_program(mg_core_tests workspace_atomic_core_check core_standalone/workspace_atomic_check.cpp)
target_link_libraries(workspace_atomic_core_check PRIVATE mg_core)
mg_apply_flags(workspace_atomic_core_check)
add_test(NAME core.workspace_atomic_standalone COMMAND mg_core_tests workspace_atomic_core_check)
set_tests_properties(core.workspace_atomic_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_atomic_check: OK")
# MG-2447: Qt-free lost save resolution (persisted, not persisted, diverged, nothing to resolve), every preset.
mg_test_program(mg_core_tests mg2447_lost_save_check core_standalone/mg2447_lost_save_check.cpp)
target_link_libraries(mg2447_lost_save_check PRIVATE mg_core)
mg_apply_flags(mg2447_lost_save_check)
add_test(NAME core.mg2447_lost_save COMMAND mg_core_tests mg2447_lost_save_check)
set_tests_properties(core.mg2447_lost_save PROPERTIES PASS_REGULAR_EXPRESSION "mg2447_lost_save_check: OK" TIMEOUT 300)

# MG-1835 (CAP-0330 AC-1): each confirmed save has its time and its delay, also while a candidate is heard (Qt-free, every preset;
# the studio's own clock: the gui test mg1835_save_time).
mg_test_program(mg_core_tests save_confirm_time_check core_standalone/save_confirm_time_check.cpp)
target_link_libraries(save_confirm_time_check PRIVATE mg_core)
mg_apply_flags(save_confirm_time_check)
add_test(NAME backlog.cap_0330.ac01_measure_confirmed_save_time_during_a COMMAND mg_core_tests save_confirm_time_check)
set_tests_properties(backlog.cap_0330.ac01_measure_confirmed_save_time_during_a PROPERTIES PASS_REGULAR_EXPRESSION "save_confirm_time_check: OK" TIMEOUT 300)

# MG-339: Qt-free durable proposal receipt check (atomic receipt, exact restore, refusals, recovery), every preset.
mg_test_program(mg_core_tests workspace_receipt_core_check core_standalone/workspace_receipt_check.cpp)
target_link_libraries(workspace_receipt_core_check PRIVATE mg_core)
mg_apply_flags(workspace_receipt_core_check)
add_test(NAME core.workspace_receipt_standalone COMMAND mg_core_tests workspace_receipt_core_check)
set_tests_properties(core.workspace_receipt_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_receipt_check: OK")

# MG-2986: the provider alternate kept beside a native fallback as a second candidate and proposal of the same attempt.
mg_test_program(mg_core_tests mg2986_provider_alternate core_standalone/mg2986_provider_alternate.cpp)
target_link_libraries(mg2986_provider_alternate PRIVATE mg_core)
mg_apply_flags(mg2986_provider_alternate)
add_test(NAME backlog.mg2986.ac01_provider_alternate_kept COMMAND mg_core_tests mg2986_provider_alternate)
set_tests_properties(backlog.mg2986.ac01_provider_alternate_kept PROPERTIES PASS_REGULAR_EXPRESSION "mg2986_provider_alternate ac01: OK")

# MG-340: Qt-free request intent journal check (intent before send, permit-only sender, refusals, budget), every preset.
mg_test_program(mg_core_tests workspace_intent_core_check core_standalone/workspace_intent_check.cpp)
target_link_libraries(workspace_intent_core_check PRIVATE mg_core)
mg_apply_flags(workspace_intent_core_check)
add_test(NAME core.workspace_intent_standalone COMMAND mg_core_tests workspace_intent_core_check)
set_tests_properties(core.workspace_intent_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_intent_check: OK")

# MG-341: Qt-free in-flight uncertainty check (outcome classification, pending decisions, explicit person-only
# resolution with acknowledged retry), every preset.
mg_test_program(mg_core_tests workspace_inflight_core_check core_standalone/workspace_inflight_check.cpp)
target_link_libraries(workspace_inflight_core_check PRIVATE mg_core)
mg_apply_flags(workspace_inflight_core_check)
add_test(NAME core.workspace_inflight_standalone COMMAND mg_core_tests workspace_inflight_core_check)
set_tests_properties(core.workspace_inflight_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_inflight_check: OK")
# MG-372: Qt-free retry policy check (failure classes, bounded linked attempt chains, explicit ambiguous retry, MG-493
# pauses, persisted accounting on the memory store; mock providers only), every preset.
mg_test_program(mg_core_tests retry_policy_core_check core_standalone/retry_policy_check.cpp)
target_link_libraries(retry_policy_core_check PRIVATE mg_core)
mg_apply_flags(retry_policy_core_check)
add_test(NAME core.retry_policy_standalone COMMAND mg_core_tests retry_policy_core_check)
set_tests_properties(core.retry_policy_standalone PROPERTIES PASS_REGULAR_EXPRESSION "retry_policy_check: OK")
# MG-2470: the take history of a retried request (every take, one candidate, nothing applied before acceptance).
mg_test_program(mg_core_tests take_history_check core_standalone/take_history_check.cpp)
target_link_libraries(take_history_check PRIVATE mg_core)
mg_apply_flags(take_history_check)
add_test(NAME backlog.r8_197.ac01 COMMAND mg_core_tests take_history_check ac01)
set_tests_properties(backlog.r8_197.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "take_history_check ac01: OK" TIMEOUT 300)
add_test(NAME core.take_history_standalone COMMAND mg_core_tests take_history_check details)
set_tests_properties(core.take_history_standalone PROPERTIES PASS_REGULAR_EXPRESSION "take_history_check details: OK" TIMEOUT 300)
# MG-373: Qt-free parallel role execution check (plan-order single writer, conflicts, shared call/token/time budget over
# workers, durable ledger under concurrency, tool-loop turns charged; mock providers only), every preset.
mg_test_program(mg_core_tests parallel_roles_core_check core_standalone/parallel_roles_check.cpp)
target_link_libraries(parallel_roles_core_check PRIVATE mg_core)
mg_apply_flags(parallel_roles_core_check)
add_test(NAME core.parallel_roles_standalone COMMAND mg_core_tests parallel_roles_core_check)
set_tests_properties(core.parallel_roles_standalone PROPERTIES PASS_REGULAR_EXPRESSION "parallel_roles_check: OK")
# MG-374: Qt-free durable critique-revision loop check (persisted rounds and stop, resume equals uninterrupted, no
# duplicate candidates, verified citations, evaluation tools under the shared budget; offline roles and mocks), every preset.
mg_test_program(mg_core_tests durable_critique_core_check core_standalone/durable_critique_check.cpp)
target_link_libraries(durable_critique_core_check PRIVATE mg_core)
mg_apply_flags(durable_critique_core_check)
add_test(NAME core.durable_critique_standalone COMMAND mg_core_tests durable_critique_core_check)
set_tests_properties(core.durable_critique_standalone PROPERTIES PASS_REGULAR_EXPRESSION "durable_critique_check: OK")
# MG-2672: a critique round whose target finding is not in the measured critique carries no bar (record, check, view).
mg_test_program(mg_core_tests mg2672_unlocated_critique_check core_standalone/mg2672_unlocated_critique_check.cpp)
target_link_libraries(mg2672_unlocated_critique_check PRIVATE mg_core)
mg_apply_flags(mg2672_unlocated_critique_check)
add_test(NAME backlog.r8_399.ac01 COMMAND mg_core_tests mg2672_unlocated_critique_check)
set_tests_properties(backlog.r8_399.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2672_unlocated_critique_check: OK" TIMEOUT 300)

# MG-2301: intentional exception bars kept by the critique loop (specs/2301-mg-2301-extends-mg-067-ai-critic).
mg_test_program(mg_core_tests critique_exception_check core_standalone/critique_exception_check.cpp)
target_link_libraries(critique_exception_check PRIVATE mg_core)
mg_apply_flags(critique_exception_check)
add_test(NAME backlog.r8_028.ac01 COMMAND mg_core_tests critique_exception_check keep)
set_tests_properties(backlog.r8_028.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "critique_exception_check: OK keep \\([0-9]+ kept rounds, exception bars unchanged, rollback named, no-exception records unchanged, resume equal\\)")
add_test(NAME backlog.r8_028.ac01_refusals COMMAND mg_core_tests critique_exception_check refusals)
set_tests_properties(backlog.r8_028.ac01_refusals PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "critique_exception_check: OK refusals \\(7 invalid cases, 0 events written\\)")
add_test(NAME backlog.r8_028.ac01_planted COMMAND mg_core_tests critique_exception_check planted)
set_tests_properties(backlog.r8_028.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "critique_exception_check: OK planted \\(passed behaviour caught\\)")
add_test(NAME core.owned_bars_repair.exception COMMAND mg_core_tests critique_exception_check early)
set_tests_properties(core.owned_bars_repair.exception PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "critique_exception_check: OK early")
# MG-375: Qt-free full song workflow check (staged five-minute seven-track study offline, plan-only and tool-use variants
# with scripted mocks and their comparison, shared budget, real-run gate label), every preset.
mg_test_program(mg_core_tests full_song_core_check core_standalone/full_song_check.cpp)
target_link_libraries(full_song_core_check PRIVATE mg_core)
mg_apply_flags(full_song_core_check)
add_test(NAME core.full_song_standalone COMMAND mg_core_tests full_song_core_check)
# MG-3034: the run timeline (not-accepted parts in run order, the earliest cascading failure, planted false timelines).
mg_test_program(mg_core_tests run_timeline_check core_standalone/run_timeline_check.cpp)
target_link_libraries(run_timeline_check PRIVATE mg_core)
mg_apply_flags(run_timeline_check)
add_test(NAME backlog.mg_3034.ac01_rejected_and_stopped_listed COMMAND mg_core_tests run_timeline_check listed)
add_test(NAME backlog.mg_3034.ac01_earliest_cascading_failure COMMAND mg_core_tests run_timeline_check cascade)
add_test(NAME backlog.mg_3034.ac01_planted_timeline_rejected COMMAND mg_core_tests run_timeline_check planted)
add_test(NAME backlog.mg_3034.ac01_real_run_order COMMAND mg_core_tests run_timeline_check order)
set_tests_properties(backlog.mg_3034.ac01_real_run_order PROPERTIES PASS_REGULAR_EXPRESSION "run_timeline_check: OK order" TIMEOUT 300)
set_tests_properties(backlog.mg_3034.ac01_rejected_and_stopped_listed PROPERTIES PASS_REGULAR_EXPRESSION "run_timeline_check: OK listed" TIMEOUT 300)
set_tests_properties(backlog.mg_3034.ac01_earliest_cascading_failure PROPERTIES PASS_REGULAR_EXPRESSION "run_timeline_check: OK cascade" TIMEOUT 300)
set_tests_properties(backlog.mg_3034.ac01_planted_timeline_rejected PROPERTIES PASS_REGULAR_EXPRESSION "run_timeline_check: OK planted" TIMEOUT 300)
set_tests_properties(core.full_song_standalone PROPERTIES PASS_REGULAR_EXPRESSION "full_song_check: OK")
# MG-1342 (specs/1342-mg-1342-privacy-provider-provider-keys-and-connection-researcher-cre): the draft a check accepted is the answer.
add_test(NAME backlog.cap_0056.ac02_accept_on_check_harness_takes_the_ch COMMAND mg_core_tests full_song_core_check accept-on-check
    "${CMAKE_CURRENT_BINARY_DIR}/cap_0056_ac02")
set_tests_properties(backlog.cap_0056.ac02_accept_on_check_harness_takes_the_ch PROPERTIES PASS_REGULAR_EXPRESSION "full_song_check: OK accept-on-check")
# MG-5403: the first note of a section, played a little early, is kept whole by the offline composer; every preset.
mg_test_program(mg_core_tests early_note_check core_standalone/early_note_check.cpp)
target_link_libraries(early_note_check PRIVATE mg_core)
mg_apply_flags(early_note_check)
foreach(_case rule parts check draft missing provider again)
    add_test(NAME core.early_note.${_case} COMMAND mg_core_tests early_note_check ${_case})
    set_tests_properties(core.early_note.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "early_note_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-5404: bars that are written again keep the early first note of the next bar, by every way in; every preset.
mg_test_program(mg_core_tests owned_bars_check core_standalone/owned_bars_check.cpp)
target_link_libraries(owned_bars_check PRIVATE mg_core)
mg_apply_flags(owned_bars_check)
foreach(_case rule fit patch region check selection ways locks stored verb evolve proposal candidate campaign campaign_new)
    add_test(NAME core.owned_bars.${_case} COMMAND mg_core_tests owned_bars_check ${_case} "${MG_FIXTURE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/owned_bars_campaign")
    set_tests_properties(core.owned_bars.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "owned_bars_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-5404: the program's own repairs of bars that begin with an early first note; every preset.
mg_test_program(mg_core_tests owned_bars_repair_check core_standalone/owned_bars_repair_check.cpp)
target_link_libraries(owned_bars_repair_check PRIVATE mg_core)
mg_apply_flags(owned_bars_repair_check)
foreach(_case revision transition form return loop arms side bass voices drums strings variant)
    add_test(NAME core.owned_bars_repair.${_case} COMMAND mg_core_tests owned_bars_repair_check ${_case} "${MG_FIXTURE_DIR}")
    set_tests_properties(core.owned_bars_repair.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "owned_bars_repair_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-1134: the record builders of a fullsong run (tool-result log, lineage, records folder, usage row, summary), every preset.
mg_test_program(mg_core_tests fullsong_records_check core_standalone/fullsong_records_check.cpp)
target_link_libraries(fullsong_records_check PRIVATE mg_core)
mg_apply_flags(fullsong_records_check)
add_test(NAME core.fullsong_records COMMAND mg_core_tests fullsong_records_check)
set_tests_properties(core.fullsong_records PROPERTIES PASS_REGULAR_EXPRESSION "fullsong_records_check: OK")
# MG-376: Qt-free session integration gate (crash, recovery, provider switch and manual edit in the guided, collaborative
# and autonomous modes: exact task ids and committed versions, no request sent, no stale overwrite), every preset.
mg_test_program(mg_core_tests session_gate_core_check core_standalone/session_gate_check.cpp)
target_link_libraries(session_gate_core_check PRIVATE mg_core)
mg_apply_flags(session_gate_core_check)
add_test(NAME core.session_gate_standalone COMMAND mg_core_tests session_gate_core_check)
set_tests_properties(core.session_gate_standalone PROPERTIES PASS_REGULAR_EXPRESSION "session_gate_check: OK")
# MG-340/MG-485 integration (migration 0006): one request charged once across the journal and ledger views, also after
# crash recovery; move-only single-use DispatchPermit. Every preset.
mg_test_program(mg_core_tests workspace_budget_link_core_check core_standalone/workspace_budget_link_check.cpp)
target_link_libraries(workspace_budget_link_core_check PRIVATE mg_core)
mg_apply_flags(workspace_budget_link_core_check)
add_test(NAME core.workspace_budget_link_standalone COMMAND mg_core_tests workspace_budget_link_core_check)
set_tests_properties(core.workspace_budget_link_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_budget_link_check: OK")
# MG-494: Qt-free resume/retry routing check (durable tool-loop crash matrix, one charge across journal and ledger with
# an adopted reservation, budget renewal, resume overview and provider switch). Every preset.
mg_test_program(mg_core_tests resume_routing_core_check core_standalone/resume_routing_check.cpp)
target_link_libraries(resume_routing_core_check PRIVATE mg_core)
mg_apply_flags(resume_routing_core_check)
add_test(NAME core.resume_routing_standalone COMMAND mg_core_tests resume_routing_core_check)
set_tests_properties(core.resume_routing_standalone PROPERTIES PASS_REGULAR_EXPRESSION "resume_routing_check: OK")
# MG-512: Qt-free transport state check (one owner, preemption, seek/pause/stop, stale refusal), every preset.
mg_test_program(mg_core_tests transport_core_check core_standalone/transport_check.cpp)
target_link_libraries(transport_core_check PRIVATE mg_core)
mg_apply_flags(transport_core_check)
add_test(NAME core.transport_standalone COMMAND mg_core_tests transport_core_check)
set_tests_properties(core.transport_standalone PROPERTIES PASS_REGULAR_EXPRESSION "transport_check: OK")

# MG-176+: Qt-free provider operations check (budget, resilience, privacy, audit), also in the core-only preset.
mg_test_program(mg_core_tests provider_ops_check core_standalone/provider_ops_check.cpp)
target_link_libraries(provider_ops_check PRIVATE mg_core)
mg_apply_flags(provider_ops_check)
add_test(NAME core.provider_ops COMMAND mg_core_tests provider_ops_check)
set_tests_properties(core.provider_ops PROPERTIES PASS_REGULAR_EXPRESSION "provider_ops_check: OK")
# MG-4362 US6: a stopped replay names the setting that differs, with the recorded and the present value.
add_test(NAME backlog.mg_4362.replay_names_setting COMMAND mg_core_tests provider_ops_check replay_settings)
set_tests_properties(backlog.mg_4362.replay_names_setting PROPERTIES PASS_REGULAR_EXPRESSION "provider_ops_check: OK replay_settings")
# MG-2357: the run setup of an audit, and two runs compared only under one task contract (scripted providers).
mg_test_program(mg_core_tests run_setup_compare_check core_standalone/run_setup_compare_check.cpp)
target_link_libraries(run_setup_compare_check PRIVATE mg_core)
mg_apply_flags(run_setup_compare_check)
add_test(NAME backlog.r8_084.ac01 COMMAND mg_core_tests run_setup_compare_check core)
set_tests_properties(backlog.r8_084.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "run_setup_compare_check core: OK" TIMEOUT 300)

# MG-298: Qt-free cloud integration regression check (smoke evidence classifier over the committed manifest and the
# real MG-128/MG-181 evidence, MCP refusals, scripted decorator chain), every preset incl. core-only. Reads files only.
mg_test_program(mg_core_tests cloud_regression_check core_standalone/cloud_regression_check.cpp)
target_link_libraries(cloud_regression_check PRIVATE mg_mcp mg_core)
target_compile_definitions(cloud_regression_check PRIVATE MG_REPO_DIR="${PROJECT_SOURCE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(cloud_regression_check)
add_test(NAME core.cloud_regression COMMAND mg_core_tests cloud_regression_check)
set_tests_properties(core.cloud_regression PROPERTIES PASS_REGULAR_EXPRESSION "cloud_regression_check: OK")
# MG-1623: a part prepared against harmony that changed since is refused with a warning naming the changed bars.
mg_test_program(mg_core_tests stale_harmony_check workspace/stale_edit/stale_harmony_check.cpp)
target_link_libraries(stale_harmony_check PRIVATE mg_core)
mg_apply_flags(stale_harmony_check)
add_test(NAME backlog.cap_0225.ac05_stale_harmony_warning COMMAND mg_core_tests stale_harmony_check)
set_tests_properties(backlog.cap_0225.ac05_stale_harmony_warning PROPERTIES PASS_REGULAR_EXPRESSION "stale_harmony_check: OK")
# MG-1633: an out-of-date part prepared again on the current song; refused when what it read changed; commits nothing.
mg_test_program(mg_core_tests stale_reapply_check workspace/stale_edit/stale_reapply_check.cpp)
target_link_libraries(stale_reapply_check PRIVATE mg_core)
mg_apply_flags(stale_reapply_check)
add_test(NAME backlog.cap_0228.ac04_disjoint_stale_edit_rebased COMMAND mg_core_tests stale_reapply_check)
set_tests_properties(backlog.cap_0228.ac04_disjoint_stale_edit_rebased PROPERTIES PASS_REGULAR_EXPRESSION "stale_reapply_check: OK")
# MG-2169 (CAP-0534 AC-2): an older whole-song proposal against the newer song: disjoint or refused.
mg_test_program(mg_core_tests stale_candidate_check workspace/stale_edit/stale_candidate_check.cpp)
target_link_libraries(stale_candidate_check PRIVATE mg_core)
mg_apply_flags(stale_candidate_check)
add_test(NAME backlog.cap_0534.ac02_stale_candidate_check COMMAND mg_core_tests stale_candidate_check)
set_tests_properties(backlog.cap_0534.ac02_stale_candidate_check PROPERTIES PASS_REGULAR_EXPRESSION "stale_candidate_check: OK")
# MG-5031: a parallel that only shows part by part is reported by the theory check and refuses no proposal.
add_test(NAME backlog.mg_5031.proposal_still_accepted COMMAND mg_core_tests stale_candidate_check by_part)
set_tests_properties(backlog.mg_5031.proposal_still_accepted PROPERTIES PASS_REGULAR_EXPRESSION "stale_candidate_check: OK by_part")
# MG-4967: another section stands in the bars that a part was made for.
mg_test_program(mg_core_tests moved_section_check workspace/stale_edit/moved_section_check.cpp)
target_link_libraries(moved_section_check PRIVATE mg_core)
mg_apply_flags(moved_section_check)
foreach(_moved IN ITEMS rule refused carry)
    add_test(NAME core.mg4967.${_moved} COMMAND mg_core_tests moved_section_check ${_moved})
    set_tests_properties(core.mg4967.${_moved} PROPERTIES PASS_REGULAR_EXPRESSION "moved_section_check: OK")
endforeach()

# MG-1237: harmonic-context conflicts in parallel role batches (ac1 bars 5-8 named, planted footprint-only merge, ac2
# no false positives). Qt-free, mock work functions only.
mg_test_program(mg_core_tests parallel_context_check workspace/parallel_context/context_stale_check.cpp)
target_link_libraries(parallel_context_check PRIVATE mg_core)
mg_apply_flags(parallel_context_check)
add_test(NAME core.parallel_role_context_stale COMMAND mg_core_tests parallel_context_check)
set_tests_properties(core.parallel_role_context_stale PROPERTIES PASS_REGULAR_EXPRESSION "context_stale_check: OK" TIMEOUT 300)

# MG-5362: finished parts are kept as candidates when a group ends without a stored joined draft (a write fails, the draft can't
# be read, the draft moved), and a compose whose draft moved isn't called complete. Qt-free, local work functions only.
mg_test_program(mg_core_tests results_kept_check workspace/parallel_context/results_kept_check.cpp)
target_link_libraries(results_kept_check PRIVATE mg_core)
mg_apply_flags(results_kept_check)
add_test(NAME core.parallel_results_kept COMMAND mg_core_tests results_kept_check batch)
set_tests_properties(core.parallel_results_kept PROPERTIES PASS_REGULAR_EXPRESSION "results_kept_check batch: OK" TIMEOUT 300)
add_test(NAME core.full_song_moved_draft COMMAND mg_core_tests results_kept_check compose)
set_tests_properties(core.full_song_moved_draft PROPERTIES PASS_REGULAR_EXPRESSION "results_kept_check compose: OK" TIMEOUT 300)

# MG-1240: draft promotion lists harmonic interference (ac1 bars 3-4 with both chord lists, planted check-off, ac2 no
# false flags). Qt-free.
mg_test_program(mg_core_tests promotion_interference_check workspace/promotion_interference/promotion_interference_check.cpp)
target_link_libraries(promotion_interference_check PRIVATE mg_core)
mg_apply_flags(promotion_interference_check)
add_test(NAME core.promotion_harmonic_interference COMMAND mg_core_tests promotion_interference_check)
set_tests_properties(core.promotion_harmonic_interference PROPERTIES PASS_REGULAR_EXPRESSION "promotion_interference_check: OK" TIMEOUT 300)

# MG-1259: role-task schedule (ac1 overlap refused before any call, planted unscheduled conflict, ac2 merge order, card
# lines, quarantine). Qt-free, counting mock work functions.
mg_test_program(mg_core_tests role_schedule_check workspace/role_schedule/role_schedule_check.cpp)
target_link_libraries(role_schedule_check PRIVATE mg_core)
mg_apply_flags(role_schedule_check)
add_test(NAME core.role_task_schedule COMMAND mg_core_tests role_schedule_check)
set_tests_properties(core.role_task_schedule PROPERTIES PASS_REGULAR_EXPRESSION "role_schedule_check: OK" TIMEOUT 300)

# MG-4768: overlapping role tasks are refused before any call on every route (side by side, whole song, realisation); the songs of every
# shipped style and windows that meet only by a ringing note still run. Qt-free, counting mock providers only.
mg_test_program(mg_core_tests mg4768_overlap_routes_check workspace/role_schedule/mg4768_overlap_routes_check.cpp)
target_link_libraries(mg4768_overlap_routes_check PRIVATE mg_core)
mg_apply_flags(mg4768_overlap_routes_check)
add_test(NAME core.mg4768.overlap_refused_on_every_route COMMAND mg_core_tests mg4768_overlap_routes_check routes
         "${CMAKE_CURRENT_SOURCE_DIR}/workspace/fixtures/concurrent_realisation_plan.mgl" "${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl")
add_test(NAME core.mg4768.shipped_songs_not_refused COMMAND mg_core_tests mg4768_overlap_routes_check songs)
set_tests_properties(core.mg4768.overlap_refused_on_every_route core.mg4768.shipped_songs_not_refused PROPERTIES
    PASS_REGULAR_EXPRESSION "mg4768_overlap_routes_check: OK" TIMEOUT 600)

# MG-1276: concurrent role realisation from one MGL plan (ac1 both arms scored and merge-checked, planted fifths;
# ac2 offline guards and dry plan). Qt-free, mock providers only.
mg_test_program(mg_core_tests concurrent_realisation_check workspace/concurrent_realisation/concurrent_realisation_check.cpp)
target_link_libraries(concurrent_realisation_check PRIVATE mg_core)
mg_apply_flags(concurrent_realisation_check)
add_test(NAME core.concurrent_realisation COMMAND mg_core_tests concurrent_realisation_check
         "${CMAKE_CURRENT_SOURCE_DIR}/workspace/fixtures/concurrent_realisation_plan.mgl")
set_tests_properties(core.concurrent_realisation PROPERTIES PASS_REGULAR_EXPRESSION "concurrent_realisation_check: OK" TIMEOUT 300)

# MG-3609: title memory and 9A rotation (rename and branch identity, repeat refusal naming the prior route, reopening by a
# new input digest, crash between journal append and index rebuild, a step never becomes O, stepreg import counts) and the
# read-only MCP tool memory.check. Qt-free, offline; links mg_mcp for the tool.
mg_test_program(mg_core_tests title_memory_check workspace/title_memory/title_memory_check.cpp)
target_link_libraries(title_memory_check PRIVATE mg_mcp)
mg_apply_flags(title_memory_check)
add_test(NAME workspace.title_memory COMMAND mg_core_tests title_memory_check "${CMAKE_CURRENT_BINARY_DIR}/title_memory_work")
set_tests_properties(workspace.title_memory PROPERTIES PASS_REGULAR_EXPRESSION "title_memory_check: OK" TIMEOUT 120)

# MG-3629 (F20) and MG-3630 (F21): the experiment lifecycle controller on synthetic fixtures (plan validation, 124 linked
# drill serial = parallel = interrupted and resumed, roles-124, cancel, stale plan and parent, unknown predicates, required
# controls, limits, proposal and credit, title lease; 9A through MG-3609 title memory; admission, QUIET, disk pressure,
# the exclusive audio lease, 30/90/300 s budgets and the 001 interruption after 53 of 54; the FR-8 forced-overload drill,
# core.experiment_overload). Qt-free, offline.
mg_test_program(mg_core_tests experiment_controller_check workspace/experiment/experiment_controller_check.cpp)
target_link_libraries(experiment_controller_check PRIVATE mg_core)
mg_apply_flags(experiment_controller_check)
foreach(_mg_section controller rotation_9a limits overload)
    string(REPLACE "_9a" "" _mg_arg "${_mg_section}")
    if(_mg_arg STREQUAL "rotation")
        set(_mg_arg rotation)
    endif()
    add_test(NAME core.experiment_${_mg_section}
        COMMAND mg_core_tests experiment_controller_check ${_mg_arg} "${CMAKE_CURRENT_BINARY_DIR}/experiment_controller_work")
    set_tests_properties(core.experiment_${_mg_section} PROPERTIES PASS_REGULAR_EXPRESSION "experiment_controller_check: OK" TIMEOUT 300)
endforeach()

# MG-3631 (F22): the replay cache (layers, key fields, quarantine, failed and partial records, failed write, the 001
# identity case, cold/warm/resumed agreement through the controller). Qt-free, offline.
mg_test_program(mg_core_tests replay_cache_check workspace/experiment/replay_cache_check.cpp)
target_link_libraries(replay_cache_check PRIVATE mg_core)
mg_apply_flags(replay_cache_check)
add_test(NAME core.replay_cache COMMAND mg_core_tests replay_cache_check "${CMAKE_CURRENT_BINARY_DIR}/replay_cache_work")
set_tests_properties(core.replay_cache PROPERTIES PASS_REGULAR_EXPRESSION "replay_cache_check: OK" TIMEOUT 120)

# MG-3632 (F23): the revision store and private pointer (crash drills at every durable boundary, corrupt child receipt,
# revalidation, retry, sibling race, stale promotion after rollback, the O-S-F lineage with the trusted pointer and the 9A
# allowance unchanged, the 001 wrong source), each hashing the installed reference before and after. Qt-free, offline.
mg_test_program(mg_core_tests revision_store_check workspace/experiment/revision_store_check.cpp)
target_link_libraries(revision_store_check PRIVATE mg_core)
mg_apply_flags(revision_store_check)
foreach(_mg_section recovery lease)
    add_test(NAME core.revision_store_${_mg_section}
        COMMAND mg_core_tests revision_store_check ${_mg_section} "${CMAKE_CURRENT_BINARY_DIR}/revision_store_work")
    set_tests_properties(core.revision_store_${_mg_section} PROPERTIES PASS_REGULAR_EXPRESSION "revision_store_check: OK" TIMEOUT 300)
endforeach()
add_test(NAME core.revision_lineage_osf
    COMMAND mg_core_tests revision_store_check osf "${CMAKE_CURRENT_BINARY_DIR}/revision_store_work")
set_tests_properties(core.revision_lineage_osf PROPERTIES PASS_REGULAR_EXPRESSION "revision_store_check: OK" TIMEOUT 300)
# The rebuildable SQLite index (mg_workspace_qt): delete and rebuild, siblings, aliases, failure reasons.
if(TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests revision_index_check workspace/experiment/revision_index_check.cpp)
    target_link_libraries(revision_index_check PRIVATE mg_workspace_qt mg_core Qt6::Core)
    mg_apply_flags(revision_index_check)
    add_test(NAME workspace_qt.revision_index_rebuild
        COMMAND mg_qt_tests revision_index_check "${CMAKE_CURRENT_BINARY_DIR}/revision_index_work")
    set_tests_properties(workspace_qt.revision_index_rebuild PROPERTIES PASS_REGULAR_EXPRESSION "revision_index_check: OK" TIMEOUT 120)
endif()

# MG-3633 (F24): experiment reporting (six 124 runs, the 001 recovery with cache reuse, partitions, denominators, rates
# and the withheld forecast, a question charged twice, transitions without evidence). Qt-free, offline.
mg_test_program(mg_core_tests experiment_report_check workspace/experiment/experiment_report_check.cpp)
target_link_libraries(experiment_report_check PRIVATE mg_core)
mg_apply_flags(experiment_report_check)
add_test(NAME core.experiment_report COMMAND mg_core_tests experiment_report_check "${CMAKE_CURRENT_BINARY_DIR}/experiment_report_work")
set_tests_properties(core.experiment_report PROPERTIES PASS_REGULAR_EXPRESSION "experiment_report_check: OK" TIMEOUT 300)
# Owner decision 144 (reporting only): rankings, proposals, states and verdicts are identical with and without edit sizes.
add_test(NAME core.experiment_edit_size_neutral COMMAND mg_core_tests experiment_report_check "${CMAKE_CURRENT_BINARY_DIR}/experiment_edit_size_work" edit_size)
set_tests_properties(core.experiment_edit_size_neutral PROPERTIES PASS_REGULAR_EXPRESSION "experiment_report_check: OK" TIMEOUT 300)

# MG-1631 (CAP-0228 AC-2): a time stop of the whole-song compose keeps every written part on the draft, reports the
# complete sections and lists the remaining parts apart from the limit message (counting clock, one worker, offline).
mg_test_program(mg_core_tests time_stop_check core_standalone/time_stop_check.cpp)
target_link_libraries(time_stop_check PRIVATE mg_core)
mg_apply_flags(time_stop_check)
add_test(NAME backlog.cap_0228.ac02_time_stop_keeps_last_section COMMAND mg_core_tests time_stop_check)
set_tests_properties(backlog.cap_0228.ac02_time_stop_keeps_last_section PROPERTIES PASS_REGULAR_EXPRESSION "time_stop_check: OK" TIMEOUT 600)
# MG-3028 (CAP-0228 AC-1): a cancel keeps the parts written before it, the last playable section and the missing parts.
mg_test_program(mg_core_tests cancel_stop_check core_standalone/cancel_stop_check.cpp)
target_link_libraries(cancel_stop_check PRIVATE mg_core)
mg_apply_flags(cancel_stop_check)
foreach(_m playable:ac01_cancel_keeps_last_playable_section missing:ac01_cancel_lists_missing_coverage review:ac01_cancel_during_the_review nothing:parts_with_nothing_to_write sent:ac01_cancel_lets_sent_parts_finish planted:ac01_planted_cancel_record_rejected)
  string(REPLACE ":" ";" _p "${_m}")
  list(GET _p 0 _mode)
  list(GET _p 1 _name)
  add_test(NAME backlog.mg_3028.${_name} COMMAND mg_core_tests cancel_stop_check ${_mode})
  set_tests_properties(backlog.mg_3028.${_name} PROPERTIES PASS_REGULAR_EXPRESSION "cancel_stop_check: OK ${_mode}" TIMEOUT 600)
endforeach()
# MG-3020: each window outcome says accepted, attempted or never attempted, why an unsent window was not sent and which
# recorded response a provider window came from; the batch summary counts the three states.
mg_test_program(mg_core_tests window_state_check core_standalone/window_state_check.cpp)
target_link_libraries(window_state_check PRIVATE mg_core)
mg_apply_flags(window_state_check)
foreach(_m states:ac01_window_states_with_response planted:ac02_planted_state_rejected summary:ac03_summary_counts workflow:ac01_declined_song_names_every_part counted:sent_parts_never_read_as_unsent shown:ac01_time_stop_names_unwritten_parts)
  string(REPLACE ":" ";" _p "${_m}")
  list(GET _p 0 _mode)
  list(GET _p 1 _name)
  add_test(NAME backlog.mg_3020.${_name} COMMAND mg_core_tests window_state_check ${_mode})
  set_tests_properties(backlog.mg_3020.${_name} PROPERTIES PASS_REGULAR_EXPRESSION "window_state_check: OK ${_mode}" TIMEOUT 300)
endforeach()

# MG-1637 (CAP-0229 AC-2): a reference licence declaration is saved with the song (workspace version, .mgproj, song
# text, later edits) and exported with it (bundle manifest); every refusal stores nothing.
mg_test_program(mg_core_tests licence_declaration_check core_standalone/licence_declaration_check.cpp)
target_link_libraries(licence_declaration_check PRIVATE mg_core)
mg_apply_flags(licence_declaration_check)
add_test(NAME backlog.cap_0229.ac02_licence_declaration_persisted COMMAND mg_core_tests licence_declaration_check)
set_tests_properties(backlog.cap_0229.ac02_licence_declaration_persisted PROPERTIES PASS_REGULAR_EXPRESSION "licence_declaration_check: OK" TIMEOUT 300)

# MG-4351: a plan that is applied to a song keeps its licence declarations, its copyright line and its AI mark, on every way a plan
# becomes a version, and in the exported package. Qt-free, offline.
mg_test_program(mg_core_tests plan_keeps_rights_check core_standalone/plan_keeps_rights_check.cpp)
target_link_libraries(plan_keeps_rights_check PRIVATE mg_mcp mg_core)
mg_apply_flags(plan_keeps_rights_check)
foreach(_mg4351 "ac01_declarations_stay;declarations;${PROJECT_SOURCE_DIR}" "ac01_attach_step;attach_step;" "ac02_line_and_mark;line_and_mark;"
                "ac03_export;export;${CMAKE_CURRENT_BINARY_DIR}/mg4351_export")
    list(GET _mg4351 0 _mg4351_name)
    list(GET _mg4351 1 _mg4351_case)
    list(GET _mg4351 2 _mg4351_arg)
    add_test(NAME backlog.mg_4351.${_mg4351_name} COMMAND mg_core_tests plan_keeps_rights_check ${_mg4351_case} "${_mg4351_arg}")
    set_tests_properties(backlog.mg_4351.${_mg4351_name} PROPERTIES PASS_REGULAR_EXPRESSION "plan_keeps_rights_check [a-z_]+: OK" TIMEOUT 600)
endforeach()

# MG-2181: song workspace guards, one case per acceptance line (atomic failure, checkpoint origin, exact restore and
# draft isolation, cross-role clashes, no acknowledgement on a failed commit). Qt-free, mock work functions only. The
# SQLite part of AC-5 is backlog.cap_0543.ac05_no_ack_before_flush (tests/workspace_saving.cmake).
mg_test_program(mg_core_tests workspace_guards_check workspace/guards/guards_check.cpp)
target_link_libraries(workspace_guards_check PRIVATE mg_core)
mg_apply_flags(workspace_guards_check)
add_test(NAME backlog.cap_0543.ac01_atomic_under_injected_post_apply_failure COMMAND mg_core_tests workspace_guards_check atomic)
add_test(NAME backlog.cap_0543.ac02_verify_checkpoint_origin COMMAND mg_core_tests workspace_guards_check origin)
add_test(NAME backlog.cap_0543.ac03_exact_restore_and_draft_isolation COMMAND mg_core_tests workspace_guards_check restore)
add_test(NAME backlog.cap_0543.ac04_report_cross_role_harmony_clashes COMMAND mg_core_tests workspace_guards_check clashes)
add_test(NAME core.workspace_guard_ack_core COMMAND mg_core_tests workspace_guards_check ack)
set_tests_properties(backlog.cap_0543.ac01_atomic_under_injected_post_apply_failure backlog.cap_0543.ac02_verify_checkpoint_origin
                     backlog.cap_0543.ac03_exact_restore_and_draft_isolation backlog.cap_0543.ac04_report_cross_role_harmony_clashes
                     core.workspace_guard_ack_core PROPERTIES PASS_REGULAR_EXPRESSION "workspace_guards_check [a-z]+: OK" TIMEOUT 300)

# MG-1938: locality count (notes outside the declared tracks and bars that differ from the base, with the denominator)
# over fixture edits and a planted change. Secondary by-construction measure. The fault recovery tally is
# backlog.cap_0392.ac01_fault_recovery_tally (tests/fault_injection.cmake).
mg_test_program(mg_core_tests workspace_locality_check workspace/locality/locality_check.cpp)
target_link_libraries(workspace_locality_check PRIVATE mg_core)
mg_apply_flags(workspace_locality_check)
add_test(NAME backlog.cap_0392.ac01_locality_count COMMAND mg_core_tests workspace_locality_check)
set_tests_properties(backlog.cap_0392.ac01_locality_count PROPERTIES PASS_REGULAR_EXPRESSION "workspace_locality_check: OK" TIMEOUT 300)

# MG-1640 (CAP-0229 AC-5): reverting an older version keeps every later edit that does not overlap it - one new version by
# the person ("Revert version N"), later tracks and bars kept; overlaps, tempo/track/lock parts, first/unknown/merge
# versions, constraints-only, stale, locked, region-locked and assistant reverts refused with nothing stored. In memory.
mg_test_program(mg_core_tests version_revert_check core_standalone/version_revert_check.cpp)
target_link_libraries(version_revert_check PRIVATE mg_core)
mg_apply_flags(version_revert_check)
add_test(NAME backlog.cap_0229.ac05_revert_older_edit_keeps_later COMMAND mg_core_tests version_revert_check)
set_tests_properties(backlog.cap_0229.ac05_revert_older_edit_keeps_later PROPERTIES PASS_REGULAR_EXPRESSION "version_revert_check: OK" TIMEOUT 300)
# end MG-1640
