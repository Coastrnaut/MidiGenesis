# Tasks: MG Chart from score, minimum (MG-3595)

**Input**: spec.md, plan.md, data-model.md, contracts/refresh.md, quickstart.md in `specs/3595-mg-3595-chart-from-score/`.
**Tests**: test-first per story (requested). Commit after every task. Build and test only through the build token.

## Phase 1: Setup

- [ ] T001 Register the check program `mg_chart_refresh_check` with the tests `core.chart_trace`,
  `core.chart_refresh`, `cli.studio.chart_from_score` and `mcp.chart_from_score` in `tests/mgl/CMakeLists.txt`. It
  links mg_studio_cli, mg_mcp and mg_core. Add a stub `tests/mgl/chart_refresh_check.cpp`.

## Phase 2: Foundational (traces, FR-001/FR-002)

- [ ] T002 Write the failing trace cases in `tests/mgl/chart_refresh_check.cpp` (`core.chart_trace`):
  - every note of the two fixture charts and small inline charts has a trace, and the keys are unique;
  - a loop's second pass has repeat 1;
  - a derived note carries its parent, derivation and child ordinal, and two children of one source differ;
  - the score, the motif labels and the SMF bytes are unchanged with and without the traces map.
- [ ] T003 Add the trace data to the expansion:
  - `NoteTrace` and the trace fields of `BuiltNote` in `include/midigenesis/mgl/chart.h`;
  - in `src/mgl/chart_expand.cpp`: trace keys on `Placed` for base events (repeat ordinal), anvil layers, KIT pitches,
    derive lines and LAYER jobs (child ordinal per parent), and the part in `note()`.
- [ ] T004 Fill the traces in `src/mgl/chart_smf.cpp`:
  - `Sounding` keeps the trace;
  - `toComposition(song, doc, std::map<StableId, NoteTrace>* traces = nullptr)` fills the map, and its output is
    unchanged.

  Then run `ctest -R "chart_"` to confirm every existing golden is byte-identical (SC-006).

## Phase 3: User Story 1 - unchanged refresh (P1)

- [ ] T005 [US1] Write the failing `core.chart_refresh` cases for an unedited import of each fixture: verdict
  `unchanged`, the text equals the source bytes, the delta is empty, and a second call gives the same bytes. Also a
  score without a chart source (`chart.project.no_source`).
- [ ] T006 [US1] Create `include/midigenesis/workspace/chart_refresh.h` and `src/workspace/chart_refresh.cpp`:
  - `RefreshResult`, `refreshFromScore(score, revision)` and `toJson` (mg.chart.refresh/1);
  - checks in plan order: no_source, source_mismatch, timing_version, F1 blocking, build;
  - the base from `chartEnvelope` and the traces from `compileChart` + `toComposition`;
  - the `unchanged` verdict and the locks/writer/counts reports.

## Phase 4: User Story 2 - exact event delta (P1)

- [ ] T007 [US2] Write the failing variant cases:
  - second repeat only, derived child (two children told apart), over/mute/ring, early insert;
  - tied controls, a changed bend, a short note (<5 ticks), a locked lane;
  - each checks the entries, their traces and fan-out, and `reproduces: true`.
- [ ] T008 [US2] Implement in `src/workspace/chart_refresh.cpp`:
  - the note delta by id, and the control delta (equal prefix and suffix, then pairwise);
  - apply-and-verify, with `chart.refresh.not_reproduced` when it fails;
  - mg.chart.delta/1 serialisation.

## Phase 5: User Story 3 - refusals (P1)

- [ ] T009 [US3] Write the failing refusal cases:
  - one per unrepresentable kind: title, key, tempo, metre, sections, chords, lane name, lane count;
  - source_mismatch, timing_version, an F1-blocked source;
  - each names its code and a first-mismatch sentence, and returns no delta.
- [ ] T010 [US3] Implement the FR-004-ordered comparison with `mismatch` sentences, and the non-deciding
  `other_changes`, in `src/workspace/chart_refresh.cpp`.

## Phase 6: User Story 4 - surfaces (P2)

- [ ] T011 [US4] Write the failing `cli.studio.chart_from_score` and `mcp.chart_from_score` cases:
  - the same bytes as the core for an unchanged, a delta and a refused version;
  - `--revision` of an older revision (racing revision);
  - `--branch` with `--revision` is `studio.usage.snapshot`;
  - an MCP unknown project id.
- [ ] T012 [US4] Add `studio chart from-score` (revision addressing, catalog, CommandRow exits {0,1,2,3,4,5,7}) in
  `src/cli/studio/studio_chart.cpp`.
- [ ] T013 [US4] Add the MCP tool `chart.from_score` (read only, `mgl.read`, `{project_id}`) in
  `src/mcp/tools/mgl_tools.cpp`.
- [ ] T014 [US4] Regenerate and update for the new tool and command, with the tool count at 87 and role lists
  unchanged:
  - the catalogs and goldens (goldens_update mcp and catalogs, regen_generated, tool-catalog.md, toolsafety census,
    cli parity map);
  - the README and docs/mcp counts, docs/cli/README.md;
  - parity-map, coverage-map and free-text-fields rows.

## Phase 7: Polish

- [ ] T015 Add the unregistered `corpus` case. Run it on proof-A-results-v2 `industrial.tsv` and `funk.tsv` as a
  development run, writing to C:/GIT/MidiGenesis-tmp/f8-corpus/ (README.txt, SHA256SUMS):
  - unchanged and planted-edit reproduction per dialect;
  - refusals by code;
  - trace collisions and the slowest song.
- [ ] T016 Merge origin/integ/build-1000, build, and run the feature tests, the `chart_` tests, the touched-area
  tests and `ctest --preset agent-ninja-product`. Report.

## Dependencies

- T001 → T002-T004 (foundational) → US1 (T005-T006) → US2 (T007-T008) and US3 (T009-T010) → US4 (T011-T014) → T015-T016.
- US2 and US3 touch the same file, so they run in sequence. The tests can run in parallel with T012/T013 drafting.

## Implementation strategy

The MVP is the traces plus US1 (no-edit byte identity). Then the delta and the refusals, then the surfaces.
