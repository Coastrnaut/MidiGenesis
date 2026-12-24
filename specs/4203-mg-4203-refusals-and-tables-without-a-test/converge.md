# Outside converge: MG-4203 (two change-walk refusals get a test; the table no longer names a retired check)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (10)
The refusals are proved by the passed gate test backlog.r8_225.ac01 and the table's note and two rows now say the check was retired. But the change walk has no product entry point yet (MG-4231 is to bring one), so no refusal is reached from a command, MCP tool or window; the table text has no test; and the comparison list the table's note points to is not in the repository.

Entry point: none. `applyChangeWalk` (src/orchestration/change_walk.cpp:180) and `startChangeWalk` (:51) are called only from tests/core_standalone/change_walk_check.cpp; no file under src/cli, src/mcp or src/gui includes include/midigenesis/orchestration/change_walk.h (spec Assumptions: MG-4231). Test: backlog.r8_225.ac01 (tier_gate, Passed), registered tests/core/CMakeLists.txt:2973-2975; the helper `refused` checks code, message text, stored events and head at change_walk_check.cpp:88-99.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 up-to-date walk, all accepted, locked notes or a lock taken away: `ws.service.locked`, nothing written | not reached (tests only): applyChangeWalk change_walk.cpp:180 -> the song service's lock rule | backlog.r8_225.ac01 (tier_gate, Passed): change_walk_check.cpp:139 ("lock_change"), :145 ("alters locked material") | "alters locked material", "lock_change"; checked by r8_225.ac01 :96 | no product caller |
| FR-002 some accepted, a broken lock: `review.walk.revalidate`, the message names the lock check | not reached: change_walk.cpp:197 ("the accepted changes cannot be applied on their own: ..."), src/orchestration/result_ingestion.cpp:135 `ingest.lock` | r8_225.ac01 (Passed): :141 | "...cannot be applied on their own: ... ingest.lock"; checked :96 | no product caller |
| FR-003 read-only song: `ws.service.read_only`, nothing written; a broken lock first | not reached: src/workspace/service.cpp:755-758 | r8_225.ac01 (Passed): :177 (all and some, readOnlySong(bool)), applied again when writable :179-182 | "workspace is open read-only"; checked :177 via :96 | no product caller |
| FR-004 walk older than a lock: `ws.service.stale`, nothing written | not reached: the version check in applyChangeWalk | r8_225.ac01 (Passed): :132-133 | "prepare it again"; checked :96 | no product caller |
| FR-005 the table says the check was retired, when, by which commit, nothing replaced it | doc: tests/governance/dispositions.json:3 (note), :3675-3696 (two rows "Not run since 2026-12-15", "retired on purpose ... cf1b87619f ... nothing replaced it"); tools/repo_check/checks/dispositions.cpp:3 | none: nothing reads the table (by design, the check stays retired) | the note and row texts above; not checked by a test | doc has no test |
| FR-006 the differences are listed by name in the feature's evidence | doc: the note (dispositions.json:3) points to specs/4203-.../evidence/dispositions-comparison.md, which is not in the repository (evidence/ holds only converge.md); tasks.md T008 puts it in MidiGenesis-tmp | none | the note's pointer; not checked | list missing from the evidence; the note names a missing file |
| SC-001 the 5 scenarios give the stated answer; song and stored events unchanged | not reached (as FR-001..FR-004) | r8_225.ac01 (Passed): :97 events and head unchanged; scenario 5 :179-182; lock elsewhere not in the way :153-182 | as above | no product caller |
| SC-002 leaving out the lock check fails scenarios 1 and 2; leaving out read-only fails 4 | none (test property) | planted runs are not in the gate; tasks.md T010 names C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md (not read here) | none | plants not in the gate, no log in the repository |
| SC-003 no sentence or row says the check or its self-test is run | doc: as FR-005 | none | as FR-005 | doc has no test |
| SC-004 the evidence list names every difference; counts add up | doc: as FR-006 | none | none | list missing (as FR-006) |

## Gaps
- FR-001..FR-004, SC-001: the change walk has no product caller; the refusals are proved only through the walk's own functions (T013, after MG-4231).
- FR-005, SC-003: the table's text is right by reading, but no test checks it.
- FR-006, SC-004: the comparison list is not in the feature's evidence, and the table's note names a file that does not exist (T011).
- SC-002: the planted runs are not in the gate and no log is named in the repository (T012).

## Planted faults 4203a to 4203c (T012, SC-002)

Run on 22 December 2026, Windows, Release, one fault at a time on the test `backlog.r8_225.ac01` (log outside the repository:
C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4203/results.md). Each fault was switched off again after its run.

| Fault | What is left out | `tests/core_standalone/change_walk_check.cpp` failed at |
|---|---|---|
| 4203a | the song service does not compare locked notes | line 145, scenario 1: the walk was applied (`CHECK failed: !r.ok()`) |
| 4203b | the check of the accepted part does not compare locks | line 141, scenario 2: expected `review.walk.revalidate` (`ingest.lock`), got `ws.service.locked` |
| 4203c | the service does not ask whether the song is read-only | line 177, scenario 4: expected `ws.service.read_only`, got `ws.store.read_only` |

The check of the table's note (`governance.dispositions_note`, FR-005, SC-003) carries its own two planted copies (the note without the
retirement, a row that claims to be kept); the plant patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-4203-note-claims-a-check.patch turns it red.

## Comparison of the table with the registered governance tests (T011, FR-006, SC-004)

The note of tests/governance/dispositions.json points here. Compared once, on 2026-12-22, at commit 9ad061f557 (the shared build of batch Q; its table is the same as on main): the rows of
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

### Registered tests without a row (13)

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

### Rows without a registered test, named in the lines that cf1b87619f took out (149)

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

### Rows without a registered test, others (33)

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

## Group 9 build, 2026-12-24 (first look by the building agent, branch feat/group-9-build-tests-docs)

- FR-005, SC-003 (the table's text had no test): closed. `governance.dispositions_note` (tests/governance/dispositions_note.cmake,
  registered in tests/repo_check/batches/mg-4203.cmake, gate tier, labels `governance,tier_fast,tier_gate`) checks the
  note and the two rows and refuses two planted copies. It passed on 2026-12-24. It has its own row in the table.
- FR-006, SC-004 (the comparison list was missing): closed. The list is in this file (section above). The table's note
  now points here and names what changed since 2026-12-22 (T011).
- SC-002 (no log of the plants named): closed. The section above names the lines (T012).
- FR-001..FR-004, SC-001 (no product caller): open, T013, after MG-4231.

```
PATH      command: cmake -DTABLE=tests/governance/dispositions.json -DWORK=<dir> -P tests/governance/dispositions_note.cmake   (as the gate test runs it)
INPUT     the table; two planted copies (the note without "nothing replaced it", a row that says keep)
SEES      "dispositions_note: OK (note and 2 rows truthful; 2 planted copies refused)"
STORED    the two planted copies under the build folder only
KILL      n/a (nothing paid or stored)
NOT       a note that claims a check: exit 1, "the note does not say 'nothing replaced it'"
TEST      governance.dispositions_note (gate tier)
```

Plant: spec-handover/planted-MG-4203-note-claims-a-check.patch; red logs in spec-handover/MG-4203-plants-run-2026-12-24/.
