# Tasks: MG-2413 Extends MG-267 Development metrics

**Input**: Design documents from `specs/2413-mg-2413-extends-mg-267-development-metrics/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/development-views.md

**Tests**: requested by the acceptance (backlog.r8_140.ac01..ac03 with planted faults).

## Phase 1: Setup

- [ ] T001 Declare the view types and functions of contracts/development-views.md in include/midigenesis/analysis/development_views.h (DevelopmentTake label "1..64 chars, unique"; outcome enum kept | lost | not_applicable | unknown)

## Phase 2: Foundational

- [ ] T002 Implement the deterministic shuffled copy (SplitMix64 seed 267 Fisher-Yates over melody-line pitches, identity rotated left by one, only pitches replaced) and `developmentAboveShuffled` (higher transformation diversity, or equal and lower motif edit distance; nullopt when either is unknown) in src/analysis/development_views.cpp

## Phase 3: User Story 1 - Seed sensitivity (P1)

**Independent test**: backlog.r8_140.ac01 and backlog.r8_140.ac01_planted.

- [ ] T003 [US1] Implement `developmentSeedSensitivity` (2..64 takes, errors development.takes.count / development.takes.label, raw values from computeDevelopmentDescriptors, changes, range, seed_sensitive = range > 1e-12 or known state differs, text) in src/analysis/development_views.cpp
- [ ] T004 [US1] ac01 and ac01-planted cases (developed/shuffled/developed takes, identical takes, unknown take, error cases; planted = first-take-only report rejected) in tests/core_standalone/mg2413_development_views_check.cpp

## Phase 4: User Story 2 - Novelty split (P1)

**Independent test**: backlog.r8_140.ac02 and backlog.r8_140.ac02_planted.

- [ ] T005 [US2] Implement `developmentNoveltySplit` (melodic = registered development.novelty_ratio raw; rhythmic = same window rule on inter-onset ticks, exact equality; unknown under the MG-267 rule) in src/analysis/development_views.cpp
- [ ] T006 [US2] ac02 and ac02-planted cases (melodic equals the registry on the fixtures; repeated-interval changing-rhythm fixture rhythmic > melodic = 0.25; short melody both unknown; planted = melodic-only report rejected) in tests/core_standalone/mg2413_development_views_check.cpp

## Phase 5: User Story 3 - Refine shuffle check (P2)

**Independent test**: backlog.r8_140.ac03 and backlog.r8_140.ac03_planted.

- [ ] T007 [US3] Implement `refineShuffleCheck` (outcomes and lost flag text) in src/analysis/development_views.cpp
- [ ] T008 [US3] ac03 and ac03-planted cases (lost, kept, not_applicable, unknown, determinism twice; planted = no-check report rejected) in tests/core_standalone/mg2413_development_views_check.cpp

## Phase 6: Polish

- [ ] T009 Register the check program and the six tests backlog.r8_140.ac01..ac03 and *_planted in tests/core/CMakeLists.txt; add core-step dropped rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate core filter drops them
- [ ] T010 Build the targets through the build token and run `ctest -R "^backlog\.r8_140\.|^core\.metric|development"` plus `^governance\.(interface_index|r6_test_honesty)$` through the test token; record results in RESUME.md
- [ ] T011 Confirm the registry count and MG-267 values are unchanged (existing MG-267 tests pass) and no CLI/schema literal was added

## Dependencies

T001 -> T002 -> (T003, T005, T007) -> their tests -> T009 -> T010 -> T011. US1, US2 and US3 are independent after T002.

## Implementation Strategy

MVP is US1; US2 and US3 follow in the same file. All in one check program with one mode per test.
