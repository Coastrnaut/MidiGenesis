# Tasks: MG-2413 Extends MG-267 Development metrics

**Input**: Design documents from `specs/2413-mg-2413-extends-mg-267-development-metrics/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/development-views.md

**Tests**: requested by the acceptance (backlog.r8_140.ac01..ac03 with planted faults).

## Phase 1: Setup

- [X] T001 Declare the view types and functions of contracts/development-views.md in include/midigenesis/analysis/development_views.h (DevelopmentTake label "1..64 chars, unique"; outcome enum kept | lost | not_applicable | unknown)

## Phase 2: Foundational

- [X] T002 Implement the deterministic shuffled copy (SplitMix64 seed 267 Fisher-Yates over melody-line pitches, identity rotated left by one, only pitches replaced) and `developmentAboveShuffled` (higher transformation diversity, or equal and lower motif edit distance; nullopt when either is unknown) in src/analysis/development_views.cpp

## Phase 3: User Story 1 - Seed sensitivity (P1)

**Independent test**: backlog.r8_140.ac01 and backlog.r8_140.ac01_planted.

- [X] T003 [US1] Implement `developmentSeedSensitivity` (2..64 takes, errors development.takes.count / development.takes.label, raw values from computeDevelopmentDescriptors, changes, range, seed_sensitive = range > 1e-12 or known state differs, text) in src/analysis/development_views.cpp
- [X] T004 [US1] ac01 and ac01-planted cases (developed/shuffled/developed takes, identical takes, unknown take, error cases; planted = first-take-only report rejected) in tests/core_standalone/mg2413_development_views_check.cpp

## Phase 4: User Story 2 - Novelty split (P1)

**Independent test**: backlog.r8_140.ac02 and backlog.r8_140.ac02_planted.

- [X] T005 [US2] Implement `developmentNoveltySplit` (melodic = registered development.novelty_ratio raw; rhythmic = same window rule on inter-onset ticks, exact equality; unknown under the MG-267 rule) in src/analysis/development_views.cpp
- [X] T006 [US2] ac02 and ac02-planted cases (melodic equals the registry on the fixtures; repeated-interval changing-rhythm fixture rhythmic > melodic = 0.25; short melody both unknown; planted = melodic-only report rejected) in tests/core_standalone/mg2413_development_views_check.cpp

## Phase 5: User Story 3 - Refine shuffle check (P2)

**Independent test**: backlog.r8_140.ac03 and backlog.r8_140.ac03_planted.

- [X] T007 [US3] Implement `refineShuffleCheck` (outcomes and lost flag text) in src/analysis/development_views.cpp
- [X] T008 [US3] ac03 and ac03-planted cases (lost, kept, not_applicable, unknown, determinism twice; planted = no-check report rejected) in tests/core_standalone/mg2413_development_views_check.cpp

## Phase 6: Polish

- [X] T009 Register the check program and the six tests backlog.r8_140.ac01..ac03 and *_planted in tests/core/CMakeLists.txt; add core-step dropped rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate core filter drops them
- [X] T010 Build the targets through the build token and run `ctest -R "^backlog\.r8_140\.|^core\.metric|development"` plus `^governance\.(interface_index|r6_test_honesty)$` through the test token; record results in RESUME.md
- [X] T011 Confirm the registry count and MG-267 values are unchanged (existing MG-267 tests pass) and no CLI/schema literal was added

## Dependencies

T001 -> T002 -> (T003, T005, T007) -> their tests -> T009 -> T010 -> T011. US1, US2 and US3 are independent after T002.

## Implementation Strategy

MVP is US1; US2 and US3 follow in the same file. All in one check program with one mode per test.

## Analyze and converge table (2026-12-22, per the analyze/converge ruling)

Read spec, plan, tasks, contracts/development-views.md, src/analysis/development_views.cpp and tests/core_standalone/mg2413_development_views_check.cpp.

| Item | Met by | Gap |
|------|--------|-----|
| FR-001 (AC-1) | src/analysis/development_views.cpp:71-110 (2..64 takes, label errors :74-79, values/changes :105, range :106, seed_sensitive :107), text :55-68; tests/core_standalone/mg2413_development_views_check.cpp:93-113 oracle1, :134-166 ac01 (identical, mixed unknown, 1 and 65 takes, duplicate and empty label) | none |
| FR-002 (AC-2) | src/analysis/development_views.cpp:117-134 (melodic = registered novelty_ratio :119, rhythmic window rule :124-133, unknown under 5 intervals :124); tests/core_standalone/mg2413_development_views_check.cpp:169-175 oracle2, :184-195 ac02 (bit-equal to registry on 4 fixtures) | none |
| FR-003 (AC-3) | src/analysis/development_views.cpp:137-169 shuffled copy, :180-186 above, :205-223 outcomes; tests/core_standalone/mg2413_development_views_check.cpp:198-204 oracle3, :207-237 ac03 (lost, kept, not_applicable, unknown, determinism) | none |
| FR-004 | no change to the metric registry files; tests/core_standalone/mg2413_development_views_check.cpp:236 MG-267 values on the developed fixture unchanged; existing core.metric_* tests | none |
| FR-005 | tests/core_standalone/mg2413_development_views_check.cpp:241-255 planted() for ac01..ac03; tests/core/CMakeLists.txt:237-250 *_planted twins | none |
| FR-006 | header and source in mg_core analysis, no Qt or network include; SplitMix64 fixed seed 267 | none |
| SC-001 | oracle1 worked values (7/0/7, 2.125/3.875, 14/3, 23/32) within 1e-12 (near() at tests/core_standalone/mg2413_development_views_check.cpp:34) | none |
| SC-002 | ac02 4 fixtures, 0 mismatches; rhythmic 1.0 on the planted fixture | none |
| SC-003 | ac03 four cases | none |
| SC-004 | 3 planted twins; registry count is checked by the existing registry tests, not by this program | count not asserted here; covered by existing tests |

Critical 0. Checklists 0 unticked.
