# Tasks: A theme that does not fit the harmony loop follows the chords in its repeats (MG-2796)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/theme-repeats.md](contracts/theme-repeats.md)

## Phase 1: Setup

- [ ] T001 Register `theme_repeat_check` (CTest `backlog.r8_523.ac01`) in tests/generators/CMakeLists.txt with its row in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [ ] T002 One loop test per cell and `repeatsFollowHarmony` in include/midigenesis/mgl/theme_follow.h and src/mgl/theme_follow.cpp

## Phase 3: User Story 1 - Repeats of a theme agree with the chords (P1)

**Independent test**: three-bar theme over a four-bar loop, twelve bars.

- [ ] T003 [US1] Apply the rule, the mark, the note and the motif use text in src/mgl/compiler.cpp
- [ ] T004 [US1] Judge the same pitches in src/mgl/lint.cpp
- [ ] T005 [US1] Checks of FR-001, FR-002, FR-003, FR-005, FR-006, FR-007 in tests/core_standalone/theme_repeat_check.cpp

## Phase 4: User Story 2 - Everything else keeps its notes (P1)

**Independent test**: controls under both rules are byte-identical.

- [ ] T006 [US2] Checks of FR-004 and of the replay in tests/core_standalone/theme_repeat_check.cpp

## Phase 5: Polish

- [ ] T007 List every changed golden below (FR-008); run the theme, lint, corpus and reproduce suites

## Dependencies

T002 before T003 and T004; T005 and T006 after T003; T007 last. T003 and T004 can run side by side.

## Implementation strategy

MVP is US1 with US2; the controls ship with the change.

## Changed goldens (FR-008)

Filled by T007.
