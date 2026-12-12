# Targeted tests: MG-1092b (slot-2, agent-ninja-release, Windows x64, 2026-12-10)

Builds through the build token, tests through the test token (cycle-time rule 2). No provider, no network.

## Test first (T003)

Slot reconfigured (`cmake --preset windows-msvc-ninja`, new MG-1062 kit sources were not yet in the Ninja graph), then
built with the T002 test change and the old product code: rc 0. `core.r8_reliability_write_real`: **failed** as
expected, `FAIL: project save, target is a folder: message names the path`, message
`cannot create backup; original preserved`. The other three cases already named the path.

## After the change (T007), build at 4bf3f1010 (both MG-1092b and MG-1062b changes in)

Build through the build token: rc 0. One test-token run, `-j 4` (lead instruction after 0xc0000142 start failures):
`r8_reliability_|r8_fault_map|util_save_atomic|project_large_import|workspace_legacy_import|motif_continuity|region_context|variant_jobs|r8_kit_regen_arms|r8_kit_ops_parity|core\.(edit|regen|selective)|cli\..*regen`:
**36 of 36 passed**, including every `core.r8_reliability_*` case, `governance.r8_fault_map`,
`governance.r8_fault_map_planted`, `core.util_save_atomic_faults/kill/race`, `core.project_large_import`,
`core.workspace_legacy_import_standalone`.

`core.r8_reliability_write_real` (verbose rerun, paths shortened to <tmp>): 4 of 4 refusals name the path, 0 FINDING lines:
- project save, parent is a file: `cannot create temporary file for '<tmp>\blocker.txt\song.mgproj'`
- MIDI write, parent is a file: `cannot write temporary file for '<tmp>\blocker.txt\song.mid'`
- project save, target is a folder: `cannot create backup of '<tmp>\target-folder.mid'; original preserved`
- MIDI write, target is a folder: `atomic rename failed for '<tmp>\target-folder.mid'`

`^(governance|docs)\.` (rerun after the lead's "builds resume" for slot-2, one test-token run, `-j 4`, `--timeout 900`):
**408 of 420 passed, 10 failed, 2 skipped**. Every failure is on the brief's known list: r6_cli_reference_complete,
r6_evidence_build_record, r6_studio_client_catalog, r8_dispositions, r8_loc_census, r8_repo_check_subcommands,
r8_module_edges, r8_source_paths, r6_studio_catalog_docs, r6_studio_cli_reference. The two skipped tests,
r6_corpus_census and r6_critique_stored_corpus, skip when the corpus is absent. No failure output names a file
changed by this feature. No test failed to start (no 0xc0000142 or -1073741502).
