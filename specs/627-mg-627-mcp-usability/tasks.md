---
description: "Task list for MG-627 MCP usability"
---

# Tasks: MCP usability (MG-627)

**Input**: `specs/627-mg-627-mcp-usability/` (spec, plan, research, data-model, contracts/mcp-usability.md, quickstart)

**Tests**: requested (test-first; contract test per output change, SC-002). All tests live in the Qt-free program
`tests/core_standalone/mcp_usability_check.cpp` (CTest `core.mcp_usability_standalone`, every preset).

## Phase 1: Setup

- [X] T001 Register `mcp_usability_core_check` (links `mg_mcp`, `MG_FIXTURE_DIR` definition) and CTest
  `core.mcp_usability_standalone` (pass regex `mcp_usability_check: OK`) in tests/workspace_bridges.cmake, re-run
  `cmake --preset windows-msvc` and `cmake --preset windows-msvc-core`
- [X] T002 Create the harness in tests/core_standalone/mcp_usability_check.cpp: real `McpServer` over
  `builtinRegistry()`, temp workspace root, `candidate.write` grant, `call()` counting tool calls and errors, helper to
  copy a corpus song from `MG_FIXTURE_DIR/mgl/corpus/songs` and to write a hand-built MGL fixture

## Phase 2: Foundational

- [X] T003 Write a hand-built MGL fixture in the test (sections INTRO/VERSE with LEAD silent in INTRO, BASS in both,
  a key change, chords without stored numerals) and its hand-computed oracle (activity map, numerals)

## Phase 3: User Story 1 - primed agent journey (P1) MVP

**Goal**: ≤ 8 calls, named metric below/above → within its calibrated non-degenerate band, gate passes (SC-001).
**Independent test**: `checkJourney` in tests/core_standalone/mcp_usability_check.cpp.

- [X] T004 [US1] Write `checkJourney` (red): open_session, list_projects, open_project (rock_iron_road copy),
  score.summary (use `active_sections` of LEAD), evaluate.metrics (track LEAD, style pop_rock, ids, compact), evolve.search
  (LEAD genes on its active sections, target objective on the band, compact, require_gate), evaluate.metrics on the
  candidate, evaluate.gate on the candidate; assert calls ≤ 8, zero errors, fit transition, gate passed, repeat run
  identical candidate revision; print a `journey:` line; in tests/core_standalone/mcp_usability_check.cpp
- [X] T005 [US1] Record the red-phase run log in .autonomy/evidence/MG-627/red-phase.log

## Phase 4: User Story 2 - discovery (P1)

**Goal**: activity map, styles list, consistent track ids (FR-001, FR-002, FR-004, FR-005).

- [X] T006 [P] [US2] Write `checkActivityMap` (summary `index`, `id`, `active_sections`; sections `active_tracks`;
  zero-note track → empty list) in tests/core_standalone/mcp_usability_check.cpp
- [X] T007 [P] [US2] Write `checkStyles` (every `analysis::styleNames()` and calibrated style listed once, sorted,
  counts; unknown style message names `metrics.styles`) in tests/core_standalone/mcp_usability_check.cpp
- [X] T008 [P] [US2] Write `checkDiagnoseTrack` (track slice `track_name` equals the summary name at `track` index;
  bar slices `track` -1 and `track_name` "") in tests/core_standalone/mcp_usability_check.cpp
- [X] T009 [US2] Implement activity map in `summary` and `sections` handlers and output schemas in src/mcp/inspection_tools.cpp
- [X] T010 [US2] Implement `metrics.styles` (catalog.read, read only) and the unknown-style message in src/mcp/evaluation_tools.cpp
- [X] T011 [US2] Implement `track_name` in `diagnose` and its schema in src/mcp/evaluation_tools.cpp

## Phase 5: User Story 3 - scoped metrics (P2)

**Goal**: FR-006.

- [X] T012 [P] [US3] Write `checkScope`: track+section counts only that track's notes in the section (`scope.notes`
  equals a hand count from score.notes); bars form; candidate target; errors `mcp.evaluate.unknown_track` (/track),
  `mcp.evaluate.unknown_section` (/section), `mcp.evaluate.scope` (section+bars, from>to); empty scope → note metrics
  `unknown` true without `value`; unscoped result has `scope.whole_song` true, in tests/core_standalone/mcp_usability_check.cpp
- [X] T013 [US3] Implement the scope (filtered copy, `scope` object) in `metrics` and its input/output schema in src/mcp/evaluation_tools.cpp

## Phase 6: User Story 4 - readable results (P2)

**Goal**: FR-003, FR-007, FR-008, FR-009.

- [X] T014 [P] [US4] Write `checkScoreLabels` (rank `values[].score == value`, `metric_value` equals evaluate.metrics
  value; search objectives the same; compare `a_score == a`, `a_value` equals metric value) in tests/core_standalone/mcp_usability_check.cpp
- [X] T015 [P] [US4] Write `checkSearchGene` (gene on a section where the track is silent → `mcp.evolve.no_candidate`
  message contains `gene 0`, the track and the section; individuals carry `rejected_gene` 0; genome entries carry
  `section` or `from_bar`/`to_bar`) in tests/core_standalone/mcp_usability_check.cpp
- [X] T016 [P] [US4] Write `checkCompact` (metrics compact omits `explanation`/`direction`, `compact` true, bytes ≤ 50%
  of default for limit 200; search compact `individuals` empty and `individuals_omitted == report.evaluations`;
  defaults unchanged) in tests/core_standalone/mcp_usability_check.cpp
- [X] T017 [P] [US4] Write `checkRoman` (derived numerals in C major `I`, `IV`, `V7`, `vi`; after a key change the new
  key is used; stored numeral kept with `score`; unknown quality → "" and `none`) in tests/core_standalone/mcp_usability_check.cpp
- [X] T018 [US4] Implement objective `score`/`metric_value` in `objectiveValuesJson` and compare labels in
  src/mcp/evolution_tools.cpp and src/mcp/evaluation_tools.cpp
- [X] T019 [US4] Implement gene attribution, genome regions, no_candidate message and compact search in src/mcp/evolution_tools.cpp
- [X] T020 [US4] Implement compact metrics in src/mcp/evaluation_tools.cpp
- [X] T021 [US4] Implement roman derivation and `roman_source` in src/mcp/inspection_tools.cpp

## Phase 7: User Story 5 - degenerate bands (P3)

**Goal**: FR-010.

- [X] T022 [P] [US5] Write `checkDegenerate` (a degenerate pop_rock band, e.g. `harmony.cadence_strength`, reports
  `band_degenerate` true and `fit_source` advisory; a non-degenerate band, e.g. `melody.stepwise_ratio`, reports
  `band_degenerate` false and `fit_source` calibrated; `metrics.styles` degenerate count equals the count found by
  scanning) and print the degenerate style/metric list in tests/core_standalone/mcp_usability_check.cpp
- [X] T023 [US5] Implement the degenerate rule (`high - low <= 2 * kCalibrationBandMargin + 1e-9`) in src/mcp/evaluation_tools.cpp

## Phase 8: Polish and verification

- [X] T024 Build Release (`cmake --build --preset windows-msvc-release -j 16`) and core Release
  (`cmake --build --preset windows-msvc-core-release -j 16`), /W4 /WX clean; logs in .autonomy/evidence/MG-627/
- [X] T025 Regenerate docs/mcp/tool-catalog.md with `midigenesis_mcp --print-catalog` and the interop goldens
  tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl, modern_2026-07-28.expected.jsonl with
  tests/scripts/mcp_refresh_goldens.py from actual output (version → `@VERSION@`); record why in .autonomy/evidence/MG-627/fixtures-why.md
- [X] T026 Document the changes (activity map, styles, scope, compact, labels, numerals, degenerate bands review list)
  in a short MG-627 section of docs/mcp/protocol.md
- [X] T027 Run `core.mcp_usability_standalone`, all `mcp|candidate|workspace` core tests and `mcp|role` Release tests,
  plus `^(governance|docs)\.`; save logs, journey line and source revision in .autonomy/evidence/MG-627/
- [X] T028 Fix any regression in existing tests (tests/unit/test_mcp_*.cpp, tests/core_standalone/*) caused by the
  additive schema changes, without weakening their assertions

## Optional real validation (not performed here)

- A real Claude Code session over MCP on a corpus song, counting calls (owner-gated: needs a person and, for in-app
  roles, provider budget). Listed only; not claimed.

## Dependencies

- Setup (T001-T002) → Foundational (T003) → tests of each story before its implementation.
- US1 journey (T004) depends on US2 activity map (T009), US3 scope (T013), US4 compact (T019, T020) and US5 rule
  (T023) to pass; it is written first (red) and turns green last.
- T024-T028 after all stories.

## Parallel opportunities

- T006, T007, T008, T012, T014-T017, T022 are test functions in one file but independent; they may be written in any order.
- Implementation files: inspection (T009, T021), evaluation (T010, T011, T013, T020, T023), evolution (T018, T019)
  can proceed in parallel by file.

## Implementation strategy

MVP = US1 with the minimum of US2-US5 it needs (activity map, scope, compact, labels); then the remaining contract
items; verify; regenerate fixtures; document.

## Phase 9: Convergence

- [X] T029 Record include/midigenesis/mcp/harmony_view.h (romanNumeralOf, public so the key-change case is contract-tested; MCP layer only) in the Project Structure of specs/627-mg-627-mcp-usability/plan.md per plan: Project Structure (unrequested)
