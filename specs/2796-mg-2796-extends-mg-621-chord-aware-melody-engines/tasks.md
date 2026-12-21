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

Reason for every row: from the second statement on, a theme that does not fit its harmony loop is fitted to the chords. The old
values stay in place and are still checked, compiled under sound rules 1.

| Golden | Old value | New value |
|---|---|---|
| corpus.json songs/pop_bright_window.mgl | 84eb70a5127d4a59e9acb10ecccdf271701e3c6493e7de1d2706ebc3398068bd | c5a35b095561060203a7f1551e67f463cd15a76070592179f481a8b95edf1d6b |
| corpus.json songs/lofi_rain_study.mgl | 0bcfc35e56bb5778601a77f4115c0b0e0ec0d63f49f4505c2f5d5b2bbc2d60b8 | 2f3edf71ba80ec429ff4dbb237301d4b84be6cd4c36063ccc749169dbdc68349 |
| corpus.json songs/folk_hill_country.mgl | 1a37830609f648b37e429abe6290587867fb8b718a2faf073d3cb73354a9bd6e | 3ca91225e34748a0d2ccc65ec0f6f1d828a8dd70a87afc850c36e5f3158f29b2 |
| corpus.json songs/cinematic_northern_gate.mgl | dc51ce4d755150ee6601382b0522d350e73e58a7e8908154f20ace5f8f86da05 | ffb16b52fcdfe21e4f44b1ef31234b7744836753551f25edaf392e8c197bc880 |
| mgl_theme_follow_check.cpp, pre-repair pop song | 84bda9f423d57abe944cd58cdb4f1a5e768630a2f09f68d17d025002a989d63c | 27c798b70bfdd99f7e7c9131bfa73bfc9a9a17097756ed143f789c161f318fa4 |
| mgl_lint_check.cpp, theme findings: cinematic, folk, lofi | 9, 5, 5 | 4, 4, 4 |

The new corpus pins are in the fields `midi_sha256_rules2` and `pin_change_rules2`. The historical records
(tests/fixtures/round5/pre-repair, tests/r6/mgl/versions) are unchanged; their tests compile under sound rules 1.
