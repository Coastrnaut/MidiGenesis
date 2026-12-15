# Fast gate scope (owner decision 96, 2026-12-14: "do the slim down now and get me a gate that passes in 30 minutes").
# Plan: docs/lab/engineering/fast-gate-plan.md. Classified names: docs/lab/engineering/fast-gate-scope.md.
#
# mg_gate_scope(<test name> <out var>) sets <out var> to one of:
#   ""        the test runs in the gate (product guards). Every test outside governance.* and docs.* is in the gate
#             unless MG_GATE_FULL_PREFIXES or MG_GATE_FULL_TESTS names it, so a new test is a product guard by default.
#   history   history and process governance: freeze, seams, registrations, wording and history words, docs count,
#             moved and retired paths, spec immutability, ledger and report freshness, evidence-build records, and the
#             study and paper records. Out of the gate. CI still runs it in phase 1 only, as a stopgap; phase 2 removes
#             these checks outright once the owner approves.
#   full      useful but slow, or a test of the research and experiment tooling or of the process tools themselves.
#             Out of the gate; CI and on demand (`ctest --preset <family>-release`, or `ctest -L ^full$`).
#   unlisted  a governance.* or docs.* name that is on none of the lists below. tests/tiers.cmake refuses it at
#             configure: add it to MG_GATE_GOVERNANCE or MG_GATE_DOCS (product guard), or to a history or full list.
# Lookup order: the gate lists, then history, then full. governance.* and docs.* names are exact names only, so every
# new one needs an explicit decision; other tests use plain names and plain prefixes (no patterns).
# Script mode: cmake -DNAMES=<file> -P tests/gate_scope.cmake prints `<gate|history|full|unlisted>\t<name>` per line.
# cmake_minimum_required comes first and unconditionally: in script mode it sets the policies before any if(); when
# include()d it repeats the top-level minimum (3.25), so the including scope's policies stay the same.
cmake_minimum_required(VERSION 3.25)
include_guard(GLOBAL)

# The lists are set inside mg_gate_scope (through this macro), because tests/tiers.cmake calls it from a deferred pass
# in the top-level directory, which does not see variables set in tests/.
macro(_mg_gate_scope_lists)
# --- history: governance.* (names after "governance."); exact names, then prefixes -----------------------------
set(MG_GATE_HISTORY_GOVERNANCE
    # freeze, frozen bytes and seams
    r6_seam_contract_frozen r6_claim_table_rules_frozen r6_construct_levels_frozen r6_order_profiles_frozen
    r6_theory_definitions_frozen r6_theory_reference_frozen r6_experiment_freeze r6_holdout_after_freeze
    r6_holdout_sealed r6_holdout_unsealed r8_freeze_pass r8_freeze_pass_selftest r7_freeze_parity r8_style_band_pinned
    # registrations, recorded runs and deviations
    r6_results_registry r6_deviation_report r6_deviation_planted r7_recorded_archives r7_recorded_inputs_no_peek
    r8_recorded_history r8_recorded_history_selftest r6_validity_cards_cite_results r6_metric_validity_table
    # pins and evidence-build records
    r6_pin_manifest r6_repin_cause r6_evidence_build_after_products r6_evidence_build_configurations
    r6_evidence_build_record r7_build_record_parity r6_theory_fixtures_manifest
    # wording and history words
    no_round_wording no_round_wording_planted round_wording_inventory r6_null_wording ledger_wording
    r8_repo_check_round_names r8_repo_check_round_names_selftest r8_manuscript_markers r8_manuscript_markers_selftest
    research_note_marks research_note_marks_selftest mg_order_start_labels
    # docs count, generated files kept out of docs
    r8_docs_count_live r8_docs_count_selftest r8_docs_spec_absence_fixture r8_generated_out_of_docs
    r8_generated_out_of_docs_selftest
    # moved and retired paths and their readers
    r8_retirement r8_retirement_selftest r8_retirement_tl009 r8_moved_paths_unread r8_moved_paths_unread_selftest
    removed_pages_in_history removed_pages_selftest r8_reader_docs_reads r8_reader_docs_reads_selftest r8_spec_readers
    r8_spec_readers_selftest r8_reproduce_rules_readers r8_reproduce_rules_readers_selftest r6_retired_checks_recorded
    r8_integration_allowed_paths r8_integration_cherry_picks r8_integration_ref_drift
    # spec immutability and lifecycle
    r6_spec_frozen_at_gate r8_spec_history_citation r8_spec_history_missing r8_spec_history_shallow
    r8_spec_history_squash r8_spec_lifecycle_delete r8_spec_lifecycle_merge r8_spec_lifecycle_refusal
    # ledger state, plan rounds and report freshness
    owner_review r6_premerge_freshness r6_readme_status r6_generated_files_regenerated r6_update_goldens_report
    r8_ledger_backlog r8_ledger_stale r8_later_id_ordering r8_status_accounting r8_ledger_roundtrip r8_ledger_four_digit
    r8_mgid_unit r6_ledger_lint r6_ledger_repath ledger_extend_negative ledger_extend_round5_negative
    ledger_extend_round6 round6_bootstrap round6_migration round6_amend_sequence round2_audit r6_merge_order
    backlog_view active_scope active_scope_negative coverage_index_counts ci_evidence gate_evidence
    gate_evidence_negative r8_dispositions r8_dispositions_selftest r8_authority_matrix r8_authority_matrix_selftest
    r8_release_candidate r8_release_checklist_data r8_release_checklist_selftest test_audit_complete test_audit_selftest
    r8_test_census r8_test_census_selftest r8_test_families r8_test_families_selftest r8_loc_census
    r8_loc_census_selftest r8_python_census r8_python_census_selftest r8_regex_census r8_regex_census_selftest
    r6_corpus_census baseline_integrity baseline_negative baseline_report
    # study and paper records: citations, claim tables, research register, review and journey records
    r6_citations_cache_hashes r6_citations_keys r6_citations_recount r6_citations_source_pins r8_citations_rule_parity
    r6_claim_table_no_instrument_backing r6_claim_table_rules r6_claim_table_weights research_register
    research_ledger_schema research_records_selftest research_rules_sources source_register_duplicates
    source_register_negative r6_style_band_sources round4_accessibility_gate round4_accessibility_gate_negative
    round5_journey_record_hygiene daw_checklist_record daw_ableton_reports daw_reaper_reports)

# --- history: docs.* (names after "docs."); the round guides and research notes, the A/B and validity records ---
set(MG_GATE_HISTORY_DOCS
    round3_guide_mg572 round3_guide_mg573 round3_guide_mg574 round3_guides_negative round4_guide_mg604
    round4_research_mg583 round4_research_negative round4_scripted_journeys round4_scripted_journeys_negative
    round5_handoff round5_handoff_negative round5_journey_oracles round5_journey_oracles_negative round5_research_mg613
    round5_research_negative prompt_kit_ab_mg625 prompt_kit_ab_negative songwriter_guide_ab_mg628
    songwriter_guide_ab_negative r6_validity_summary r7_track_b_runbook)

# --- full: governance.* that test the process and experiment tools (exact names after "governance.") --------
set(MG_GATE_FULL_DOCS "")
set(MG_GATE_FULL_GOVERNANCE
    build_token cmake_script_policy cmake_script_policy_selftest distribution gate_core_step_dropped_list
    gate_core_step_dropped_list_selftest gate_family_parity gate_preset_family_manifest gate_unknown_option
    gate_waiver job_run lab_bin_drop ledger_archived_rows ledger_batch ledger_crash_safety ledger_validator qt_attribution
    r6_agent_slot_cmake r6_agent_slot_refusals r6_bundle_canonical r6_bundle_verify r6_bundle_volatile_split
    r6_cleanroom_compare r6_cleanroom_planted_diff r6_construct_stats r6_corpus_loader r6_critique_stored_corpus
    r6_critique_validation_set r6_drift_clean r6_drift_planted r6_drift_unmarked r6_experiment_scaffold
    r6_experiment_script_lint r6_family_holm_once r6_fuzz_oracle_selftest r6_gate_known_flaky r6_gate_redact_home
    r6_gate_workflow_manifest_equal r6_gate_workflow_resume r6_journal_atomic r6_journal_kill_points
    r6_journal_kill_points_2 r6_journal_kill_points_3 r6_journal_kill_points_4 r6_journal_kill_points_5
    r6_journal_kill_points_6 r6_journal_kill_points_7 r6_journal_kill_points_8 r6_journal_reference
    r6_journal_resume r6_journal_torn_record r6_ledger_cpp_bind_diff r6_ledger_cpp_bind_start_failure
    r6_ledger_cpp_evidence_diff r6_ledger_cpp_lint_diff r6_ledger_cpp_negative r6_ledger_cpp_record_diff
    r6_ledger_cpp_roundtrip r6_ledger_cpp_set_diff r6_ledger_cpp_validate_diff r6_lineage_chain r6_lineage_check
    r6_lineage_prov_schema r6_mg_ledger_commands r6_mtmm_stats r6_multiplicity_claim_families
    r6_multiplicity_registry r6_multiplicity_unregistered_refused r6_multiverse r6_no_python_tooling
    r6_no_python_tooling_selftest r6_operator_clock r6_operator_exit_codes r6_operator_replay_detects
    r6_operator_replay_identity r6_operator_skills_commands r6_operator_skills_cover r6_operator_skills_lint
    r6_operator_transcript_chain r6_operator_transcript_dirty r6_operator_transcript_redaction
    r6_operator_transcript_schema r6_operator_wrapper_schema r6_operator_wrapper_table
    r6_oracle_metric_family_parity r6_oracle_stats_parity r6_owner_tools_cmake r6_perf_runner_cmake
    r6_pipeline_not_run r6_pipeline_order r6_pipeline_plan r6_pipeline_reuse r6_release_complete r6_release_reuse
    r6_release_verify r6_repo_check_batch_parity r6_repo_check_helpers r6_reproduce_planted_difference
    r6_reproduce_rebuilds r6_reproduce_timing_tolerated r6_reproduce_wrong_build r6_runner r6_runner_bin_root
    r6_runner_method_gate r6_runner_null_report r6_runner_raw_p_only r6_runner_refuses_changed_hash
    r6_runner_refuses_unvalidated_method r6_runner_wrong_build r6_selfcheck_planted r6_selfcheck_postflight
    r6_selfcheck_preflight r6_stats_cluster_bootstrap_sim r6_stats_effects r6_stats_parity r6_stats_parity_native
    r6_stats_power r6_stats_reference_values r6_stats_tost r6_tables_all_outcomes r6_tables_deterministic
    r6_tables_render r6_theory_reference r6_theory_reference_selftest r6_tooling_portable
    r6_tooling_portable_selftest r7_cmake_scripts_portable r7_equivalence_report r7_experiment_scripts
    r7_harness_mutation_driver r7_repo_check_portable r7_residual_python r7_runner_parity r7_stats_binding
    r7_stats_no_std_distributions r7_thin_wrappers r8_candidate_checks_data r8_candidate_checks_selftest
    r8_disposable_candidate r8_native_fixture_faults r8_no_python_selftest r8_serial_locks_b
    r8_stats_oracle_coverage r8_stats_oracle_coverage_selftest r8_test_select_fixture r8_test_select_selftest
    r8_test_temp_reset repo_check_helpers_shard2 repo_check_helpers_shard3 sbom temp_cleanup temp_cleanup_selftest
    temp_leak temp_leak_extended temp_leak_selftest)

# --- full: other tests (plain prefixes of the whole name, and single names) ------------------------------------
# research and experiment tooling (mg_evidence), the operator and studio-client families, and the stats and research
# oracles. The kill census (cli.r6_studio_script_kill_census and its shards _2.._4, MG-697/MG-1200) stays in the gate:
# it is the live-process workspace save and recovery guard, and each shard runs other authored scripts. Each slow single test took a minute or more in the 12-12 gate (MG-1000 run
# 20261212T172615Z).
set(MG_GATE_FULL_PREFIXES
    evidence. research. cli.operator_ cli.r6_operator_ cli.studio_client_cli_parity cli.r6_studio_client_)
set(MG_GATE_FULL_TESTS
    oracle.theory_parity oracle.stats_bootstrap_mc oracle.stats_methods_contract oracle.study_statistics
    oracle.validity_statistics oracle.rng_reference
    cli.r8_explicit_inputs cli.r6_studio_catalog_sufficiency cli.r6_compose_rounds_run cli.r7_plan_set
    cli.r6_studio_analyze_seams_block cli.r7_theory_fixtures_generate ne6.reserve_last_2u)

# --- gate: governance.* and docs.* product guards (exact names; every other governance/docs name is refused) ---
set(MG_GATE_GOVERNANCE
    accessibility_claims accessibility_claims_negative accessibility_review accessibility_review_negative frozen_files
    frozen_files_selftest
    architecture architecture_negative cli_auth cli_auth_selftest edit_paths edit_paths_negative
    evaluation_protocol evaluation_protocol_negative generated_staleness_labels handoff handoff_negative
    ia_catalogue ia_catalogue_negative keyboard_journey keyboard_journey_negative msvc_flags_guard
    offline_probe_negative offline_probe_selftest oracle_independence owner_scripts owner_scripts_selftest
    owner_walkthrough owner_walkthrough_negative portable_math_calls portable_math_calls_selftest protocol
    protocol_negative provider_privacy provider_privacy_negative qt_forward_decl qt_forward_decl_negative
    qt_free_core qt_free_core_selftest qt_tests_headless quality_gate quality_gate_negative
    r6_auto_dependency_direction r6_bench_report_schema r6_boundary_engine_heldout r6_boundary_transition_heldout
    r6_brief_robustness_selftest r6_cli_docs r6_cli_parity r6_cli_parity_planted r6_cli_reference_complete
    r6_cli_reference_deterministic r6_fault_set_manifest r6_fixture_manifest r6_injection_corpus_manifest
    r6_install_without_python r6_mcp_interop_structural r6_mgl_diag_registry_fresh r6_mgl_grammar_diff
    r6_mgl_grammar_fresh r6_mgl_mine_diagnostics r6_mgl_mine_diagnostics_redaction r6_model_ref_single_source
    r6_multikey_redaction r6_musicxml_xsd_skip_reason r6_oracle_smf_parity r6_paraphrase_set r6_paraphrase_targets
    r6_paraphrase_typology r6_role_subset_census r6_studio_action_audit r6_studio_catalog_covers_entries
    r6_studio_catalog_docs r6_studio_cli_reference r6_studio_client_catalog r6_studio_client_schema
    r6_test_honesty r6_test_lists_per_area r6_theory_definitions_v2 r7_corpus_single_reader r7_evidence_no_qt
    r7_fixture_regeneration r7_fp_flags r7_generator_independence r7_linux_dev_only r7_linux_presets
    r7_no_duplicate_checks r7_skills_executables r7_source_bytes r7_source_bytes_selftest r7_test_oracle_allowlist
    r7_tests_no_holdout_names r7_windows_only_labels r8_baseline_fixture r8_baseline_repeatable
    r8_build_timing_fixture r8_capability_catalog r8_capability_catalog_selftest r8_coverage_denominator_selftest
    r8_dep_graph_fixture r8_dep_graph_selftest r8_e07_mutation_groups r8_extended_tier r8_fault_map
    r8_fault_map_planted r8_module_edges r8_module_edges_selftest r8_musical_baseline r8_musical_baseline_selftest
    r8_oracle_contamination r8_oracle_isolation r8_read_trace_fixture r8_read_trace_selftest
    r8_repo_check_subcommands r8_repo_check_subcommands_selftest r8_resources_digests r8_resources_manifest
    r8_run_honesty r8_run_honesty_selftest r8_source_paths r8_source_paths_selftest r8_test_paths
    r8_test_paths_selftest r8_timing_summary_selftest reconcile_no_side_effects release_docs release_docs_negative
    release_readiness release_readiness_negative repo_check_skip repo_search_selftest screenshot_inventory
    screenshot_inventory_selftest threat_model threat_model_negative workspace_access workspace_access_negative
    workspace_access_negative_sql workspace_adr workspace_adr_negative workspace_envelope_oracle
    workspace_fault_oracle workspace_schema_oracle workspace_sqlite_oracle workspace_sqlite_oracle_native
    workspace_sqlite_oracle_native_planted_corrupt workspace_sqlite_oracle_native_planted_schema)
set(MG_GATE_DOCS
    artwork audit_fields audit_fields_selftest bench_field_name check check_negative cli_runbook
    cli_runbook_selftest guide_ai_composer guide_audit_facts guide_audit_facts_negative
    guide_developer_architecture guide_facts_negative guide_privacy_security ia_catalogue_view jargon_check
    jargon_check_negative jargon_check_selftest mgl_grammar_complete mgl_grammar_complete_negative
    online_offer_policy panel_reference panel_reference_negative r6_cli_cookbook_runs r6_engines_determinism_scope
    r6_model_reference_pickup r6_operator_desktop_walkthrough r6_operator_guide_commands
    r6_operator_walkthrough_no_settings r6_readme_loopback_wording r6_spec215_soft_tempo r6_studio_action_audit
    song_album_guide_mg640 song_album_guide_negative)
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
    if(name MATCHES "^(governance|docs)[.](.*)$")
        set(family "${CMAKE_MATCH_1}")
        set(rest "${CMAKE_MATCH_2}")
        if(family STREQUAL "governance")
            set(gate_list MG_GATE_GOVERNANCE)
            set(history_list MG_GATE_HISTORY_GOVERNANCE)
            set(full_list MG_GATE_FULL_GOVERNANCE)
        else()
            set(gate_list MG_GATE_DOCS)
            set(history_list MG_GATE_HISTORY_DOCS)
            set(full_list MG_GATE_FULL_DOCS)
        endif()
        if(rest IN_LIST ${gate_list})
            set(scope "")
        elseif(rest IN_LIST ${history_list})
            set(scope history)
        else()
            if(rest IN_LIST ${full_list})
                set(scope full)
            else()
                set(scope unlisted)
            endif()
        endif()
    elseif(name IN_LIST MG_GATE_FULL_TESTS)
        set(scope full)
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
