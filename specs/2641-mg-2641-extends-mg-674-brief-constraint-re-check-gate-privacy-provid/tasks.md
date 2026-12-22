---
description: "Tasks for MG-2641 part 1: brief re-check on the delivered notes; AC-5 proof"
---

# Tasks: MG-2641 part 1

**Tests**: requested by the acceptance (backlog.r8_368.ac01, backlog.r8_368.ac05).

## Phase 1: Setup

- [X] T001 Write specs/2641-mg-2641-extends-mg-674-brief-constraint-re-check-gate-privacy-provid/RESUME.md

## Phase 2: User Story 1 - delivered-file re-check (P1)

- [X] T002 [US1] Write tests/orchestration/recheck/delivered_notes_recheck_check.cpp: song from MGL (C major, 96 BPM, 4/4); deliver = compositionToSmf V3 -> writeSmf -> readSmf -> smfToComposition; moved-key revision (pitches +5, declared key C major, claim "kept") refused naming key; velocity-only accepted; truncated file refused by the reader; brief states tempo, metre, key only
- [X] T003 [US1] Planted declared-key rule in the same file: the assertion helper run on it must fail
- [X] T004 [US1] Register backlog.r8_368.ac01 in tests/privacy_provider.cmake

## Phase 3: User Story 2 - AC-5 proof (P2)

- [X] T005 [US2] Register backlog.r8_368.ac05 in tests/privacy_provider.cmake running mg_core_tests studio_song_accept_plan_value_check on its own work folder (PASS_REGULAR_EXPRESSION "studio_song_accept_plan_value_check: OK")

## Phase 4: Polish

- [X] T006 Dropped-list rows for backlog.r8_368.ac01/ac05 in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T007 Build mg_core_tests, run quickstart tests plus governance checks; plant the declared-key rule as the product rule once if feasible; delete RESUME.md

## Dependencies

T002 -> T003 -> T004; T005 independent; T006 after T004/T005; T007 last.

## Implementation strategy

MVP: US1. US2 is a registration only.
