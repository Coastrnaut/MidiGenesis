# Tasks: MG-254 Advanced generator composition

**Input**: Design documents from `specs/254-mg-254-advanced-generator-composition/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/pipeline.md, quickstart.md
**Tests**: requested (test-first, constitution V).

## Phase 1: Setup

- [X] T001 Register the Qt-free check executable `pipeline_core_check` (CTest `core.generator_pipeline`, PASS `pipeline_check: OK`, every preset) and CLI tests `cli.pipeline_run` / `cli.pipeline_reject` in tests/CMakeLists.txt (FR-010)
- [X] T002 [P] Create fixture documents tests/fixtures/pipeline/melody_bass.json (generate lead + transform + follow bass + drums + merge, outputs lead/bass/drums), tests/fixtures/pipeline/rhythm_pitch.json and tests/fixtures/pipeline/bad_forward_ref.json (FR-001, FR-004)

## Phase 2: Foundational (test-first)

- [X] T003 Write tests/core_standalone/pipeline_check.cpp against the contract API (parse/validate/run/apply) covering all oracles of plan Â§Oracles; record the failing build in .autonomy/evidence/MG-254/red-phase-build.log (constitution V)
- [X] T004 Declare types, bounds constants (32 stages, 16 outputs, 64 bars, 4096 notes per layer, 8 transforms per stage, 16 repetitions; stage id `[a-z0-9_]{1,32}`; startBar 0..1023) and functions in include/midigenesis/generators/pipeline.h (FR-001, FR-007)

## Phase 3: User Story 1 - Declare and run a pipeline (P1) MVP

**Independent test**: determinism, direct-equivalence, identity, order and provenance sections of `core.generator_pipeline`.

- [X] T005 [US1] Implement `parsePipeline`/`parsePipelineText` (schema `midigenesis.pipeline`, version 1, unknown keys and args refused) in src/generators/pipeline.cpp (FR-001, FR-009)
- [X] T006 [US1] Implement whole-document `validatePipeline` (ids, earlier-only references, op and transform names, finite in-range args, strategy known/enabled, role among strategy roles, static layer types) in src/generators/pipeline.cpp (FR-003, FR-004, FR-007)
- [X] T007 [US1] Implement `runPipeline` with the generate stage (`registry.run` on `root.substream("pipeline:"+id)`), the motif/rhythm/expression/arrangement transforms (transpose, transpose_degrees, invert, retrograde, augment, diminish, sequence, snap_chord, quantize, groove, velocity, humanize, articulation, double_octave, clamp_range) and merge, canonical layer order, note-cap checks in src/generators/pipeline.cpp (FR-002, FR-005, FR-007)
- [X] T008 [US1] Implement per-stage `StageRecord`, result fingerprint and `pipelineResultJson` in src/generators/pipeline.cpp (FR-006)

## Phase 4: User Story 2 - Condition one layer on another (P1)

**Independent test**: conditioning-invariant section of `core.generator_pipeline`.

- [X] T009 [US2] Implement `follow` (grid every N beats, first onset per grid cell, highest chord tone below the source in range, tonic-triad fallback, skipped count) in src/generators/pipeline.cpp (FR-002)
- [X] T010 [US2] Implement `rhythm_pitch` (rhythm layer timing, pitch layer pitch sequence cycled in onset order; percussion pitch source refused) in src/generators/pipeline.cpp (FR-002, FR-003)

## Phase 5: User Story 3 - Apply safely (P2)

**Independent test**: apply section of `core.generator_pipeline` (byte comparisons, rollback).

- [X] T011 [US3] Implement `applyPipeline` (copy, bind by track id or role or new track, refuse locked tracks, keep locked notes and out-of-region events, drop/clip layer notes to the region, allocate ids, commit only on full success) and `contextFromComposition` in src/generators/pipeline.cpp (FR-008)

## Phase 6: User Story 4 - Bounded, explained failures (P2)

**Independent test**: negative table (>= 15 documents) in `core.generator_pipeline`; `cli.pipeline_reject`.

- [X] T012 [US4] Ensure every error names the stage and uses a documented `pipeline.*` code; pitch range, diminish-below-1-tick and note-cap failures in src/generators/pipeline.cpp (FR-007, FR-009)
- [X] T013 [US4] Add the `pipeline` CLI command (fixture context or `--project`, `--seed`, `--out`, `--json`, exit codes 2/3/4/5/6) and usage line in src/cli/main.cpp (FR-010)

## Phase 7: Polish & Cross-Cutting

- [X] T014 [P] Write docs/guides/generator-pipelines.md (schema, operation x type table, transforms, errors, CLI, determinism and lock rules, no quality claims)
- [X] T015 [P] Add MG-254 feature notes (lineage S043, S044, S051; no new sources) to docs/research/round2-musical-intelligence.md
- [X] T016 Build Debug/Release (/W4 /WX), run targeted and regression CTest (catalog, baseline, studio) and the core-only preset, recording the Release wall time of `core.generator_pipeline` against the < 2 s plan goal; save .autonomy/evidence/MG-254/feature-check.log (FR-011, SC-005)

## Dependencies

T001-T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> (T009, T010) -> T011 -> T012 -> T013 -> T014/T015 -> T016.
US2 depends on US1 runtime; US3 depends on US1; US4 hardens all.

## Parallel Opportunities

T002 with T001; T014 with T015. All implementation shares one source file, so it is sequential.

## Implementation Strategy

MVP = US1 (declare, run, provenance). Then conditioning (US2), safe apply (US3), negative hardening and CLI (US4).

## Phase 8: Convergence

- [X] T017 Add a CLI test that generates a project and applies tests/fixtures/pipeline/melody_bass.json to it with `--project` (tests/CMakeLists.txt) per FR-010 (partial)
- [X] T018 Test that a failing strategy in a custom registry yields `pipeline.stage_failed` naming the stage and the strategy's code in tests/core_standalone/pipeline_check.cpp per spec Edge Cases (partial)
- [X] T019 Test applying a pipeline to a region beyond the composition's current length in tests/core_standalone/pipeline_check.cpp per spec Edge Cases (partial)
