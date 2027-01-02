# All product tests run by default. Expensive tooling checks use full.
# Registered-run self-tests are selected together by -L registered_run.
# Unknown governance and documentation names remain configure errors.
cmake_minimum_required(VERSION 3.25)
include_guard(GLOBAL)

# The lists are set inside mg_gate_scope (through this macro), because tests/tiers.cmake calls it from a deferred pass
# in the top-level directory, which does not see variables set in tests/.
macro(_mg_gate_scope_lists)
set(MG_GATE_RUN_CHECKS
    evidence.run_preflight_selftest
    governance.r6_bundle_canonical
    governance.r6_bundle_verify
    governance.r6_bundle_volatile_split
    governance.r6_cleanroom_compare
    governance.r6_cleanroom_planted_diff
    governance.r6_deviation_planted
    governance.r6_deviation_report
    governance.r6_experiment_design_guards
    governance.r6_experiment_script_lint
    governance.r6_family_holm_once
    governance.r6_multiplicity_registry
    governance.r6_multiplicity_unregistered_refused
    governance.r6_operator_transcript_chain
    governance.r6_operator_transcript_redaction
    governance.r6_pipeline_not_run
    governance.r6_pipeline_order
    governance.r6_pipeline_plan
    governance.r6_pipeline_reuse
    governance.r6_runner_null_report
    governance.r6_runner_raw_p_only
    governance.r6_stats_cluster_bootstrap_sim
    governance.r6_stats_effects
    governance.r6_stats_parity
    governance.r6_stats_parity_native
    governance.r6_stats_power
    governance.r6_stats_reference_values
    governance.r6_stats_tost
    governance.r6_tables_all_outcomes
    governance.r7_corpus_single_reader
    governance.r7_evidence_no_qt
    governance.r7_stats_binding
    governance.r7_stats_no_std_distributions
    governance.r8_stats_oracle_coverage
    governance.r8_stats_oracle_coverage_selftest)
# Reserved safeguards remain outside the product gate.
set(MG_GATE_RESERVED_GOVERNANCE
    r6_holdout_after_freeze r6_holdout_sealed r6_holdout_unsealed)

# Reserved safeguards remain outside the product gate.
set(MG_GATE_RESERVED_DOCS "")

# --- full: governance.* that test the process and experiment tools (exact names after "governance.") --------
# MG-4465, MG-4573, MG-4535, MG-4574: page promise texts, CI docs only (their specs: "new CI docs test").
set(MG_GATE_FULL_DOCS mg_4465_quickstart_text factory_usage_headroom_text mg_4535_keys_text factory_plan_argv_text factory_hold_before_start_text factory_bar_rule_text)
set(MG_GATE_FULL_GOVERNANCE
    build_token build_token_pools build_token_reserve
    cmake_script_policy cmake_script_policy_selftest distribution gate_core_step_dropped_list
    gate_core_step_dropped_list_selftest gate_family_parity
    gate_preset_family_manifest gate_unknown_option gate_waiver job_run lab_bin_drop ledger_archived_rows ledger_batch
    ledger_crash_safety ledger_validator r6_agent_slot_builds r6_agent_slot_cmake r6_agent_slot_refusals
    r6_experiment_scaffold r6_gate_known_flaky r6_gate_redact_home r6_gate_temp
    r6_gate_workflow_resume
    r6_ledger_cpp_evidence_diff r6_ledger_cpp_lint_diff
    r6_ledger_cpp_record_diff r6_ledger_cpp_set_diff
    r6_ledger_cpp_validate_diff r6_no_python_tooling r6_no_python_tooling_selftest
    r6_oracle_stats_parity r6_perf_runner_cmake
    r6_repo_check_helpers
    r7_residual_python
    r8_disposable_candidate r8_native_fixture_faults r8_no_python_selftest
    build_token_queue r8_test_select_fixture r8_test_temp_reset repo_check_helpers_shard2
    repo_check_helpers_shard3 sbom temp_cleanup temp_cleanup_selftest temp_leak temp_leak_extended
    r8_later_id_ordering r8_ledger_backlog r8_ledger_four_digit r8_ledger_roundtrip
    r8_ledger_stale r8_mgid_unit r8_status_accounting)

# --- full: other tests (plain prefixes of the whole name, and single names) ------------------------------------
# research and experiment tooling (mg_evidence), the operator and studio-client families, and the stats and research
# oracles. The kill census (cli.r6_studio_script_kill_census and its shards _2.._4, MG-697/MG-1200) stays in the gate:
# it is the live-process workspace save and recovery guard, and each shard runs other authored scripts. Each slow single test took a minute or more in the 12-12 gate (MG-1000 run
# 20261212T172615Z).
set(MG_GATE_FULL_PREFIXES
    evidence. research. cli.operator_ cli.r6_operator_ cli.studio_client_cli_parity cli.r6_studio_client_)
set(MG_GATE_FULL_TESTS
    oracle.theory_parity
    cli.r8_explicit_inputs cli.r6_studio_catalog_sufficiency cli.r6_compose_rounds_run cli.r7_plan_set
    cli.r6_studio_analyze_seams_block cli.r7_theory_fixtures_generate
    core.archive_container_zip64_large test_workspace_archive_large backlog.mg_3023.sc003_timing)

# --- gate after all: single fast tests under a full prefix (audit gaps, closeout/audit-gaps-1.md, 2026-12-29) ----------
# Each took under 10 s, runs in a work folder of its own on planted inputs, and guards money, keys, privacy, saving or a
# record (closeout/test-wording-708.tsv). The slow ones of the same families stay full (named there).
set(MG_GATE_JOINED_TESTS
    evidence.r8_sources_keys evidence.r8_sources_recount evidence.r8_sources_claims evidence.r8_sources_privacy
    evidence.r8_sources_report evidence.r8_sources_equivalence evidence.r8_sources_dispositions evidence.r8_sources_no_network
    evidence.r8_kit_rec_lineage evidence.r8_kit_rec_verify evidence.r8_kit_rec_sanitize evidence.r8_kit_rec_curate
    evidence.r8_kit_rec_replay evidence.r8_kit_rec_seed_request evidence.r8_kit_rec_refusal evidence.r8_kit_ver_check
    evidence.status_guard_sealed evidence.status_guard_paid evidence.status_guard_single evidence.status_guard_malformed
    evidence.status_guard_list evidence.lakh_stats_no_per_song evidence.role_passk evidence.role_passk_refusals
    evidence.composite_resists_hack evidence.kit_base_check evidence.harmonise_families evidence.harmonise_one_family_refused
    evidence.mg3586_e43_fixture evidence.mg3586_e43_fixture_planted
    evidence.mg3587_validity_cards evidence.mg3587_validity_cards_planted evidence.groove_reference
    evidence.giga_select evidence.giga_hash evidence.giga_dedup evidence.giga_refusals evidence.giga_determinism
    evidence.contract_options_planted evidence.cli_backend_fields
    # second piece: the rest of the evidence tools' checks under 10 s that need no Python and read no closed input
    evidence.r8_kit_def_valid evidence.r8_kit_def_invalid evidence.r8_kit_def_version evidence.r8_kit_def_migrate
    evidence.r8_kit_def_map evidence.r8_kit_def_nodocs evidence.r8_kit_def_scaffold
    evidence.r8_kit_ops_plan evidence.r8_kit_ops_modes evidence.r8_kit_ops_env evidence.r8_kit_ops_generate
    evidence.r8_kit_ops_child evidence.r8_kit_ops_parity evidence.r8_kit_ops_cancel evidence.r8_kit_ops_overhead
    evidence.r8_kit_ops_catalog
    evidence.r8_kit_rec_recover evidence.r8_kit_rec_fidelity_s8 evidence.r8_kit_rec_fidelity_s9
    evidence.r8_kit_ver_roundtrip evidence.r8_kit_ver_compare evidence.r8_kit_ver_paired evidence.r8_kit_ver_faults
    evidence.r8_kit_ver_packet evidence.r8_kit_ver_boundary
    evidence.r8_kit_prom_corpus evidence.r8_kit_prom_determinism evidence.r8_kit_prom_regress evidence.r8_kit_prom_record
    evidence.r8_kit_prom_drift
    evidence.r8_kit_recipe_promote evidence.r8_kit_recipe_refusals evidence.r8_kit_recipe_status evidence.r8_kit_recipe_pair
    evidence.r8_kit_recipe_retire
    evidence.r8_kit_ctl_n1n3 evidence.r8_kit_ctl_n2n4 evidence.r8_kit_ctl_p1p2 evidence.r8_kit_ctl_expect
    evidence.r8_kit_ctl_boundary evidence.r8_kit_ctl_dev
    evidence.r8_kit_scoped_dryrun evidence.r8_kit_scoped_pair evidence.r8_kit_scoped_nolock evidence.r8_kit_scoped_refusal
    evidence.r8_kit_scoped_repair evidence.r8_kit_scoped_records evidence.r8_kit_scoped_safety
    evidence.r8_audit_rules evidence.r8_audit_text evidence.r8_audit_motif evidence.r8_audit_report evidence.r8_audit_key
    evidence.r8_audit_corpus
    evidence.r7_preflight evidence.r7_preflight.part2 evidence.r7_preflight.part3 evidence.r7_preflight.part4
    evidence.r7_preflight.part5 evidence.r7_result_check evidence.r7_freeze evidence.r7_equiv_compare
    evidence.r8_call_provenance evidence.r8_inv_pair_fields evidence.r8_inv_pair_fields_mutant evidence.r8_invariant_map_selftest
    evidence.e31_empty_arm evidence.lane_switch evidence.cli_backend_check evidence.campaign_rerun_prepare
    evidence.campaign_seeds evidence.brief_grammar evidence.r8_drift_markers evidence.reproduce_labels
    evidence.lakh_select evidence.lakh_refusals evidence.lakh_summary evidence.lakh_stats_rules evidence.lakh_stats_determinism
    evidence.lakh_stats_refusals evidence.fidelity_compare evidence.fidelity_members evidence.fidelity_run
    research.review_gate research.review_gate_negative
    # MG-3810, MG-3811: a sealed entry is refused before anything starts (3.5 to 9.5 s in the slots' runs of record)
    evidence.sealed_equiv_run_refused evidence.sealed_prereg_entry_refused evidence.sealed_prereg_script_refused
    evidence.run_all_named_sealed_refused
    # MG-3811: a full run that cannot start anything still records the sealed and the paid entry as left out (one plan, one run)
    evidence.run_all_left_out_recorded
    # MG-1833: a run whose calls differ from its frozen plan or its registration is refused (planted records only)
    evidence.provenance_check
    # MG-5368: a run stopped at every point and resumed (3.8 to 4.5 s each, run alone). Named exception, ruling 567: the first one guards against
    # lost work and stays up to 120 s; each of the other two goes out at 30 s and then keeps a log of its own
    evidence.run_all_stopped_between_records evidence.run_all_stopped_in_record evidence.run_all_stopped_in_file
    # MG-5369: a registered run's self-check record is kept (1.0 s, run alone; over 10 s it goes out)
    evidence.selfcheck_keeps_record
    # MG-908, MG-956: a word that looks like a key is refused, by `mg_evidence` and by its `op` (seven short program starts)
    evidence.key_like_word_refused
    # MG-1336: the spend ledger check on made-up files: an unregistered policy, a sealed path, no input path in the report (0.2 s)
    evidence.spend_reconcile_cli
    # MG-737: the operator's transcripts, asked from mg_evidence without Python (new, not timed yet)
    evidence.op_transcript_schema evidence.op_transcript_redaction
    # MG-4168: a title whose newest revision is damaged or missing
    evidence.history_title evidence.history_prov
    # MG-1506: split bundles, checksum lists and sealed names in kit verify
    evidence.kit_records_bundle_parts evidence.kit_records_sha256sums evidence.kit_records_sealed_names
    # MG-3927: one real output of each bundle and lineage command matches exactly one shape of the schema (0.3 to 1.0 s, run alone)
    evidence.bundle_schema_shapes
    # MG-1324: record-scan never says "0 hits" for a record that it could not read completely
    evidence.record_scan_unreadable evidence.record_scan_personal_list evidence.record_scan_utf16
    evidence.record_scan_compressed evidence.record_scan_paths evidence.record_scan_secrets evidence.record_scan_names
    evidence.record_scan_links evidence.record_scan_colours evidence.record_scan_length_bytes evidence.record_scan_accented
    # MG-2008: the file names in an evidence manifest have forward slashes (one small folder)
    evidence.manifest_forward_slashes)

# --- gate: governance.* and docs.* product guards (exact names; every other governance/docs name is refused) ---
set(MG_GATE_GOVERNANCE
    accessibility_claims accessibility_claims_negative accessibility_review accessibility_review_negative
    daw_checklist_record frozen_files frozen_files_selftest interface_index interface_index_selftest architecture architecture_indirect architecture_negative hashed_files_lf cli_auth cli_auth_selftest connection_sites dispositions_note
    edit_paths edit_paths_negative generated_staleness_labels handoff handoff_negative ia_catalogue
    ia_catalogue_negative keyboard_journey keyboard_journey_negative msvc_flags_guard
    network_census network_census_plant_file network_census_plant_policy
    offline_probe_negative song_backup_guard_selftest offline_probe_selftest oracle_independence owner_scripts panels_docked panels_docked_selftest
    owner_scripts_selftest owner_walkthrough owner_walkthrough_negative portable_math_calls
    portable_math_calls_selftest provider_privacy provider_privacy_negative send_rights_routes send_rights_routes_selftest size_report size_report_fixtures qt_forward_decl
    qt_forward_decl_negative qt_free_core qt_free_core_selftest qt_tests_headless quality_gate
    quality_gate_negative r6_auto_dependency_direction r6_bench_report_schema r6_boundary_engine_heldout
    r6_boundary_transition_heldout r6_brief_robustness_selftest r6_cli_docs r6_cli_parity
    r6_cli_parity_planted r6_cli_reference_complete r6_cli_reference_deterministic
    r6_install_without_python r6_mcp_interop_structural r6_mgl_diag_registry_fresh r6_mgl_grammar_diff
    r6_mgl_grammar_fresh r6_mgl_mine_diagnostics r6_mgl_mine_diagnostics_redaction
    r6_model_ref_single_source r6_multikey_redaction r6_musicxml_xsd_skip_reason r6_oracle_smf_parity
    r6_studio_action_audit r6_studio_catalog_covers_entries r6_studio_catalog_docs
    r6_studio_cli_reference r6_studio_client_catalog r6_studio_client_schema r6_test_honesty no_live_calls_env own_consent_store
    r6_test_lists_per_area r7_fp_flags r7_generator_independence r7_linux_dev_only r7_linux_presets
    r7_no_duplicate_checks r7_skills_executables r7_source_bytes r7_source_bytes_selftest
    r7_test_oracle_allowlist r7_tests_no_holdout_names r7_windows_only_labels r8_baseline_fixture
    r8_baseline_repeatable r8_build_timing_fixture r8_capability_catalog r8_capability_catalog_selftest
    r8_coverage_denominator_selftest r8_dep_graph_fixture r8_dep_graph_selftest r8_docs_count_selftest r8_python_census_selftest test_audit_planted test_audit_selftest
    r8_docs_spec_absence_fixture r8_e07_mutation_groups
    r8_extended_tier r8_fault_map r8_fault_map_planted r8_module_edges r8_module_edges_selftest
    r8_musical_baseline r8_musical_baseline_selftest r8_oracle_contamination r8_oracle_isolation
    r8_read_trace_fixture r8_read_trace_selftest r8_repo_check_subcommands
    r8_repo_check_subcommands_selftest r8_resources_digests r8_resources_manifest r8_source_paths
    r8_source_paths_selftest r8_test_paths r8_test_paths_selftest r8_timing_summary_selftest
    reconcile_no_side_effects release_docs release_docs_negative release_readiness
    release_readiness_negative repo_check_skip repo_search_selftest rng_draw_order rng_draw_order_selftest screenshot_inventory
    screenshot_inventory_selftest temp_leak_selftest threat_model threat_model_negative workspace_access worktree_removal_guarded worktree_removal_guarded_selftest
    workspace_access_negative workspace_access_negative_sql workspace_adr workspace_adr_negative
    workspace_envelope_oracle workspace_fault_oracle workspace_fault_oracle_cold workspace_schema_oracle workspace_sqlite_oracle
    workspace_sqlite_oracle_native workspace_sqlite_oracle_native_planted_corrupt
    workspace_sqlite_oracle_native_planted_schema r6_injection_corpus_manifest r6_role_subset_census
    r6_theory_definitions_frozen r6_theory_definitions_v2 r6_theory_fixtures_manifest r6_theory_reference
    r6_theory_reference_frozen r6_theory_reference_selftest r8_release_candidate
    r8_release_checklist_data r8_release_checklist_selftest
    r8_serial_locks_b r7_thin_wrappers r6_oracle_metric_family_parity qt_attribution r6_tooling_portable r6_tooling_portable_selftest
    r7_equivalence_report r7_harness_mutation_driver r7_repo_check_portable r7_cmake_scripts_portable r8_test_select_selftest
    r8_candidate_checks_selftest r8_candidate_checks_data gate_build_manifest gate_pinned_script r6_owner_tools_cmake
    r6_ledger_cpp_bind_quotes r6_ledger_cpp_roundtrip r6_ledger_cpp_negative r6_ledger_cpp_bind_diff
    r6_ledger_cpp_bind_start_failure r6_mg_ledger_commands
    ledger_pass_rules ledger_audit_rules gate_quiet r6_gate_workflow_manifest_equal r6_fuzz_oracle_selftest
    r6_agent_slot_lost_work r6_mgl_grammar_diff_planted release_regression_runner
    r8_reproduce_rules_readers r8_reproduce_rules_readers_selftest r8_research_map_readers r8_research_map_readers_selftest r6_style_band_sources r8_style_band_pinned
    r6_corpus_census r6_corpus_census_planted r6_drift_clean r6_drift_planted r6_drift_planted_slow r6_drift_unmarked r6_tables_render r6_tables_deterministic
    r8_manuscript_markers r8_manuscript_markers_selftest
    r6_citations_recount r8_citations_rule_parity
    # MG-681 and MG-888, away from cf1b87619f, back since 2026-12-29: planted inputs only
    r6_fault_set_manifest r6_operator_transcript_dirty
    # MG-659, away and back like them: the real frozen fixture set against its manifest
    r6_fixture_manifest
    # MG-570, MG-1285: the planted refusals of a gate's evidence, away and back like them
    gate_evidence_negative
    # MG-961: the operator's skill texts, without Python
    operator_skills_table
    # MG-138, away from cf1b87619f, back since 2026-12-29: the owner's rule against specialized neural music models
    active_scope active_scope_negative
    # MG-4111: a published folder's programs name its commit
    drop_commit drop_commit_selftest)
set(MG_GATE_DOCS
    ai_verbs_consent artwork audit_fields audit_fields_selftest bench_field_name build_guide_commands_exist check check_negative
    mg_4554_budget_text mg_4558_ai_guide_text mg_4405_save_and_close_text
    cli_runbook cli_runbook_selftest command_line_batches plan_and_critique_texts documented_commands_run guide_ai_composer guide_audit_facts
    guide_audit_facts_negative guide_developer_architecture guide_facts_negative guide_privacy_security
    ia_catalogue_view jargon_check jargon_check_negative jargon_check_selftest mgl_grammar_complete
    mgl_grammar_complete_negative online_offer_policy panel_reference panel_reference_negative r6_cli_cookbook_runs
    r6_engines_determinism_scope r6_model_reference_pickup r6_operator_desktop_walkthrough
    r6_operator_guide_commands r6_operator_walkthrough_no_settings r6_readme_loopback_wording r6_spec215_soft_tempo
    r6_studio_action_audit song_album_guide_mg640 song_album_guide_negative soundfont_limits failure_paths
    user_flows r7_track_b_runbook
    # MG-2067, MG-4013, MG-4446: statements of reference texts against the program or the statistics file (no writes)
    metric_scope_text mgl_reference_directives genre_statistics_notice)
endmacro()

function(_mg_gate_scope_starts out name)
    set(hit OFF)
    foreach(p IN LISTS ARGN)
        string(FIND "${name}" "${p}" at)
        if(at EQUAL 0)
            set(hit ON)
            break()
        endif()
    endforeach()
    set(${out} ${hit} PARENT_SCOPE)
endfunction()

function(mg_gate_scope name out)
    _mg_gate_scope_lists()
    set(scope "")
    if(name IN_LIST MG_GATE_RUN_CHECKS)
        set(scope registered_run)
    elseif(name MATCHES "^(governance|docs)[.](.*)$")
        set(family "${CMAKE_MATCH_1}")
        set(rest "${CMAKE_MATCH_2}")
        if(family STREQUAL "governance")
            set(gate_list MG_GATE_GOVERNANCE)
            set(reserved_list MG_GATE_RESERVED_GOVERNANCE)
            set(full_list MG_GATE_FULL_GOVERNANCE)
        else()
            set(gate_list MG_GATE_DOCS)
            set(reserved_list MG_GATE_RESERVED_DOCS)
            set(full_list MG_GATE_FULL_DOCS)
        endif()
        if(rest IN_LIST ${gate_list})
            set(scope "")
        elseif(rest IN_LIST ${reserved_list})
            set(scope full)
        else()
            if(rest IN_LIST ${full_list})
                set(scope full)
            else()
                set(scope unlisted)
            endif()
        endif()
    elseif(name IN_LIST MG_GATE_FULL_TESTS)
        set(scope full)
    elseif(name IN_LIST MG_GATE_JOINED_TESTS)
        set(scope "")
    else()
        _mg_gate_scope_starts(slow "${name}" ${MG_GATE_FULL_PREFIXES})
        if(slow)
            set(scope full)
        endif()
    endif()
    set(${out} "${scope}" PARENT_SCOPE)
endfunction()

if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE AND DEFINED NAMES)
    file(STRINGS "${NAMES}" _names)
    foreach(_n IN LISTS _names)
        string(STRIP "${_n}" _n)
        if(_n STREQUAL "")
            continue()
        endif()
        mg_gate_scope("${_n}" _s)
        if(_s STREQUAL "")
            set(_s gate)
        endif()
        message("${_s}\t${_n}")
    endforeach()
endif()
