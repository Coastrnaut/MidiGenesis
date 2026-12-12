# Tasks: Absolute shared-run rule for short exact quotes (MG-1243)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/shared-run.md, quickstart.md

## Phase 1: Setup

- [X] T001 Add the run-rule constants (min notes 6, min beats 8, version "mg-1243/1") to include/midigenesis/analysis/originality_screen.h

## Phase 2: Foundational

- [X] T002 Implement exact steps on a 480-per-quarter grid and the longest common run (earliest song position, then earliest reference position) in src/analysis/originality_screen.cpp

## Phase 3: User Story 1 - two exact bars of a long reference are flagged (P1)

**Independent test**: `core.screen_shared_run`.

- [X] T003 [US1] Add `shared_run` {notes, beats} and `run_hit` to every match, add rows for run hits with overlap 0, and make `run_hit` decide the outcome too, in src/analysis/originality_screen.cpp
- [X] T004 [US1] Add case `shared_run` to tests/core_standalone/screen_modes_check.cpp (synthetic 64-bar reference; bars 9-10 quoted transposed inside unrelated material: overlap < 0.35, run >= 8 notes and 8 beats, outcome hit; rerun byte-identical, SC-003) and register it in tests/screen_modes_core.cmake

## Phase 4: User Story 2 - shorter runs are not flagged (P1)

- [X] T005 [US2] Extend the `shared_run` case in tests/core_standalone/screen_modes_check.cpp: one-beat overlap clear; a run one note short and a run one beat short have run_hit false

## Phase 5: User Story 3 - the rule is visible and on the command line (P2)

- [X] T006 [US3] Write `run_rule` (min_notes, min_beats, exact, version) in every report in src/analysis/originality_screen.cpp and add it to the `studio screen` output schema in src/cli/studio/studio_screen.cpp
- [X] T007 [P] [US3] Add fixtures tests/fixtures/screen_modes/long_ref.mgl, quote_song.mgl, refs_long.json (synthetic) and a README paragraph
- [X] T008 [US3] Add case `shared_run` to tests/cli/studio/screen/screen_modes.cmake and the foreach list in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T009 Regenerate tests/fixtures/r6_screen/golden_screen.json (only added fields may differ, FR-006) and run the MG-669 screen tests and quickstart.md steps

## Dependencies

T001 -> T002 -> T003 -> T004/T005; T006 after T003; T007 parallel; T008 after T006/T007; T009 last.

## Implementation strategy

MVP is US1 (T001-T004); US2 adds the negative controls; US3 the report contract and CLI.
