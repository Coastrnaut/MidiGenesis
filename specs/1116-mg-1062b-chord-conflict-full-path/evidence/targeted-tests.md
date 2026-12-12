# Targeted tests: MG-1062b (slot-2, agent-ninja-release, Windows x64, 2026-12-10)

Builds through the build token, tests through the test token (cycle-time rule 2). No provider, no network.

## Build and feature run (T005, T006), build at 4bf3f1010

Build: rc 0 (the overload in `include/midigenesis/generators/edit.h` / `src/generators/edit.cpp` and the test).
Test first: the fixture calls the registry-taking overload, so it cannot compile without the seam; the seam was added
in the same commit as the test and the build is the first run.

`core.motif_continuity` (verbose): passed.
- `us2: full-path chord conflict -> regen.context_conflict: chord G at 3.4 has no tone within 6 semitones of pitch 64
  inside register [63,66]; nothing was changed; song unchanged` (event hash and project text equal before/after)
- `us2: full-path control [60,67] -> last-beat pitch 62`
- unknown strategy through the test registry: `regen.unknown_strategy`, event hash unchanged
- the existing MG-1062 cases (US1, step-level conflict, 160-run sweep, drums, US4) unchanged; `motif_continuity_check: OK`

Area run (`-j 4`, same test-token run as MG-1092b): 36 of 36 passed, including `core.motif_continuity`,
`core.region_context_standalone`, `core.variant_jobs`, `evidence.r8_kit_regen_arms`, `evidence.r8_kit_ops_parity`,
`core.regen_scope_standalone`, `core.regen_scope_oracle`, `core.regen_import_oracle`, `core.regen_undo_standalone`,
`core.selective_acceptance_standalone`, `core.edit_sync`. No `cli.*regen` test is registered; `src/cli` is untouched.

## T007 exposure check

`git grep -l test_final_beat_64`: only `tests/core_standalone/motif_continuity_check.cpp` and this feature's
data-model.md, plan.md and tasks.md. The built-in catalog, CLI, MCP, studio and MGL are untouched.

`^(governance|docs)\.` (rerun after the lead's "builds resume" for slot-2, one test-token run, `-j 4`, `--timeout 900`):
**408 of 420 passed, 10 failed, 2 skipped**. Every failure is on the brief's known list: r6_cli_reference_complete,
r6_evidence_build_record, r6_studio_client_catalog, r8_dispositions, r8_loc_census, r8_repo_check_subcommands,
r8_module_edges, r8_source_paths, r6_studio_catalog_docs, r6_studio_cli_reference. The two skipped tests,
r6_corpus_census and r6_critique_stored_corpus, skip when the corpus is absent. No failure output names a file
changed by this feature. No test failed to start (no 0xc0000142 or -1073741502).
