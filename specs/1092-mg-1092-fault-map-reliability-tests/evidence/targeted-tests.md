# Targeted tests: MG-1092 (slot-8, agent-ninja-release, Windows x64, 2026-12-10)

Cycle-time rule 2 targeted run after the last `git merge` of round8/integ (d2f36608f); the batch gate is the full run.

## Feature tests (`^(core\.r8_reliability_|governance\.r8_fault_map)`, at 514590673)

20 of 20 passed (11 MG-1092 cases, 6 MG-1093 path cases, 2 map checks, `governance.r8_test_temp_reset`):
crash_loop (20 rounds, each file on the last acknowledged revision or the next), crash_paused, race_service and
race_queue (200 of 200 rounds with one winner), write_faults (5 injected steps, typed codes create io.open, write and
flush io.write, backup io.backup, replace io.rename), write_real (4 real failures; one FINDING, see findings.md),
malformed_smf (417 inputs), malformed_mgl (567), malformed_json (1692): 0 untyped, 0 over 2000 ms; process_tree,
process_temp; governance.r8_fault_map (25 rows at that commit; 26 after F40-19) and governance.r8_fault_map_planted
(5 of 5 refused).

## Area and governance tests (`^((governance|docs)\.|core\.util_|core\.r8_reliability_)`, 455 tests)

430 passed, 25 failed:
- 11 on the brief's known list (r6_evidence_build_record, r8_dispositions, r6_studio_client_catalog,
  r6_studio_catalog_docs, r6_cli_reference_complete, r6_studio_cli_reference, r8_repo_check_subcommands, r8_module_edges,
  r8_loc_census, r8_source_paths and their siblings).
- 14 build-provenance tests (r6_release_*, r6_reproduce_*, r6_selfcheck_*, r6_runner_*, r6_pipeline_reuse,
  r6_evidence_build_configurations): `wrong_build: midigenesis_studio_core release source_commit '<head>-dirty' != ...`,
  because only `mg_core_tests` had been rebuilt in the slot. After the full build (659/659) all 14 were rerun and passed (with governance.r6_pipeline_order and r6_runner_wrong_build, 24 of 24).
- governance.r6_corpus_census, r6_critique_stored_corpus and ledger_extend_negative failed under load and passed when
  rerun alone (4 tests, -j 4).
