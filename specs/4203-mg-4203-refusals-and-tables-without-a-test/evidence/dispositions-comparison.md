# Table of governance checks against the registered tests

Compared once, on 2026-12-22, at commit 9ad061f557 (the shared build of batch Q; its table is the same as on main): the rows of
`tests/governance/dispositions.json` and the tests that `ctest -N` lists with a name beginning `governance.` in the full Release build on Windows.

| | Count |
|---|---|
| Rows of the table | 452 |
| Registered governance tests | 283 |
| In both | 270 |
| Rows without a registered test | 182 |
| Registered tests without a row | 13 |

270 + 182 = 452 rows, 270 + 13 = 283 tests. No test has two rows.

Every row without a test still says "keep" or "undecided". Nothing is corrected here (spec, Clarifications); whether the table is kept is the lead's
decision. No registered test and no gate step reads it.

## Registered tests without a row (13)

- `governance.gate_build_manifest`
- `governance.gate_pinned_script`
- `governance.gate_quiet`
- `governance.interface_index`
- `governance.interface_index_selftest`
- `governance.network_census`
- `governance.network_census_plant_file`
- `governance.network_census_plant_policy`
- `governance.r6_drift_planted_slow`
- `governance.r6_experiment_design_guards`
- `governance.r6_ledger_cpp_bind_quotes`
- `governance.rng_draw_order`
- `governance.rng_draw_order_selftest`

## Rows without a registered test, named in the lines that cf1b87619f took out (149)

- `governance.active_scope`
- `governance.active_scope_negative`
- `governance.backlog_view`
- `governance.baseline_integrity`
- `governance.baseline_negative`
- `governance.baseline_report`
- `governance.ci_evidence`
- `governance.coverage_index_counts`
- `governance.daw_ableton_reports`
- `governance.daw_checklist_record`
- `governance.daw_reaper_reports`
- `governance.evaluation_protocol`
- `governance.evaluation_protocol_negative`
- `governance.gate_evidence`
- `governance.gate_evidence_negative`
- `governance.ledger_extend_negative`
- `governance.ledger_extend_round5_negative`
- `governance.ledger_extend_round6`
- `governance.ledger_wording`
- `governance.mg_order_start_labels`
- `governance.no_round_wording`
- `governance.no_round_wording_planted`
- `governance.owner_review`
- `governance.protocol`
- `governance.protocol_negative`
- `governance.r6_citations_cache_hashes`
- `governance.r6_citations_keys`
- `governance.r6_citations_source_pins`
- `governance.r6_claim_table_no_instrument_backing`
- `governance.r6_claim_table_rules`
- `governance.r6_claim_table_weights`
- `governance.r6_construct_levels_frozen`
- `governance.r6_corpus_loader`
- `governance.r6_critique_stored_corpus`
- `governance.r6_critique_validation_set`
- `governance.r6_experiment_freeze`
- `governance.r6_fault_set_manifest`
- `governance.r6_fixture_manifest`
- `governance.r6_generated_files_regenerated`
- `governance.r6_journal_atomic`
- `governance.r6_journal_kill_points`
- `governance.r6_journal_kill_points_3`
- `governance.r6_journal_reference`
- `governance.r6_journal_resume`
- `governance.r6_journal_torn_record`
- `governance.r6_ledger_lint`
- `governance.r6_ledger_repath`
- `governance.r6_lineage_chain`
- `governance.r6_lineage_check`
- `governance.r6_lineage_prov_schema`
- `governance.r6_merge_order`
- `governance.r6_metric_validity_table`
- `governance.r6_multiplicity_claim_families`
- `governance.r6_multiverse`
- `governance.r6_null_wording`
- `governance.r6_operator_clock`
- `governance.r6_operator_exit_codes`
- `governance.r6_operator_replay_detects`
- `governance.r6_operator_replay_identity`
- `governance.r6_operator_wrapper_schema`
- `governance.r6_operator_wrapper_table`
- `governance.r6_order_profiles_frozen`
- `governance.r6_paraphrase_set`
- `governance.r6_paraphrase_targets`
- `governance.r6_paraphrase_typology`
- `governance.r6_pin_manifest`
- `governance.r6_premerge_freshness`
- `governance.r6_readme_status`
- `governance.r6_release_complete`
- `governance.r6_release_reuse`
- `governance.r6_release_verify`
- `governance.r6_repin_cause`
- `governance.r6_repo_check_batch_parity`
- `governance.r6_reproduce_planted_difference`
- `governance.r6_reproduce_rebuilds`
- `governance.r6_reproduce_timing_tolerated`
- `governance.r6_reproduce_wrong_build`
- `governance.r6_results_registry`
- `governance.r6_retired_checks_recorded`
- `governance.r6_runner_refuses_unvalidated_method`
- `governance.r6_seam_contract_frozen`
- `governance.r6_selfcheck_planted`
- `governance.r6_selfcheck_postflight`
- `governance.r6_selfcheck_preflight`
- `governance.r6_spec_frozen_at_gate`
- `governance.r6_update_goldens_report`
- `governance.r6_validity_cards_cite_results`
- `governance.r7_build_record_parity`
- `governance.r7_fixture_regeneration`
- `governance.r7_freeze_parity`
- `governance.r7_recorded_archives`
- `governance.r7_recorded_inputs_no_peek`
- `governance.r7_runner_parity`
- `governance.r8_authority_matrix`
- `governance.r8_authority_matrix_selftest`
- `governance.r8_dispositions`
- `governance.r8_dispositions_selftest`
- `governance.r8_docs_count_live`
- `governance.r8_docs_count_selftest`
- `governance.r8_docs_spec_absence_fixture`
- `governance.r8_freeze_pass`
- `governance.r8_freeze_pass_selftest`
- `governance.r8_generated_out_of_docs`
- `governance.r8_generated_out_of_docs_selftest`
- `governance.r8_loc_census`
- `governance.r8_loc_census_selftest`
- `governance.r8_moved_paths_unread`
- `governance.r8_moved_paths_unread_selftest`
- `governance.r8_python_census`
- `governance.r8_python_census_selftest`
- `governance.r8_reader_docs_reads`
- `governance.r8_reader_docs_reads_selftest`
- `governance.r8_recorded_history`
- `governance.r8_recorded_history_selftest`
- `governance.r8_regex_census`
- `governance.r8_regex_census_selftest`
- `governance.r8_repo_check_round_names`
- `governance.r8_repo_check_round_names_selftest`
- `governance.r8_retirement`
- `governance.r8_retirement_selftest`
- `governance.r8_retirement_tl009`
- `governance.r8_run_honesty`
- `governance.r8_run_honesty_selftest`
- `governance.r8_spec_readers`
- `governance.r8_spec_readers_selftest`
- `governance.r8_test_census`
- `governance.r8_test_census_selftest`
- `governance.r8_test_families`
- `governance.r8_test_families_selftest`
- `governance.removed_pages_in_history`
- `governance.removed_pages_selftest`
- `governance.research_ledger_schema`
- `governance.research_note_marks`
- `governance.research_note_marks_selftest`
- `governance.research_records_selftest`
- `governance.research_register`
- `governance.research_rules_sources`
- `governance.round2_audit`
- `governance.round4_accessibility_gate`
- `governance.round4_accessibility_gate_negative`
- `governance.round5_journey_record_hygiene`
- `governance.round6_amend_sequence`
- `governance.round6_bootstrap`
- `governance.round6_migration`
- `governance.round_wording_inventory`
- `governance.source_register_duplicates`
- `governance.source_register_negative`
- `governance.test_audit_complete`
- `governance.test_audit_selftest`

## Rows without a registered test, others (33)

These were taken out by other commits, or renamed; which commit was not looked up for each of them.

- `governance.r6_claim_table_rules_frozen`
- `governance.r6_construct_stats`
- `governance.r6_evidence_build_after_products`
- `governance.r6_evidence_build_configurations`
- `governance.r6_evidence_build_record`
- `governance.r6_journal_kill_points_2`
- `governance.r6_journal_kill_points_4`
- `governance.r6_journal_kill_points_5`
- `governance.r6_journal_kill_points_6`
- `governance.r6_journal_kill_points_7`
- `governance.r6_journal_kill_points_8`
- `governance.r6_mtmm_stats`
- `governance.r6_operator_skills_commands`
- `governance.r6_operator_skills_cover`
- `governance.r6_operator_skills_lint`
- `governance.r6_operator_transcript_dirty`
- `governance.r6_operator_transcript_schema`
- `governance.r6_runner`
- `governance.r6_runner_bin_root`
- `governance.r6_runner_method_gate`
- `governance.r6_runner_refuses_changed_hash`
- `governance.r6_runner_wrong_build`
- `governance.r7_experiment_scripts`
- `governance.r8_integration_allowed_paths`
- `governance.r8_integration_cherry_picks`
- `governance.r8_integration_ref_drift`
- `governance.r8_spec_history_citation`
- `governance.r8_spec_history_missing`
- `governance.r8_spec_history_shallow`
- `governance.r8_spec_history_squash`
- `governance.r8_spec_lifecycle_delete`
- `governance.r8_spec_lifecycle_merge`
- `governance.r8_spec_lifecycle_refusal`
