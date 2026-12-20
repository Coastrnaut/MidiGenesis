# Tasks: Zipf melody rhythm choice (MG-3787)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/rhythm-choice.md](contracts/rhythm-choice.md)

## Phase 1: Setup

- [ ] T001 Register CTest `backlog.cap_0504.ac03_zipf_melody_rhythm_choice` (driver `zipf_rhythm_check`, pass text `zipf_rhythm_check: OK`, timeout 300) in tests/generators/CMakeLists.txt
- [ ] T002 [P] Add the sorted dropped-list row for `backlog.cap_0504.ac03_zipf_melody_rhythm_choice` in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [ ] T003 Add the unit "choice (0 steady eighths, 1 Zipf note values, 2 long-short)" for parameter `rhythm` (override `zipf_melody.rhythm`) in src/generators/catalog_units.inc

## Phase 3: User Story 1 - Choose the rhythm of a Zipf melody (P1)

**Independent test**: three rhythm values on one seed give three different onset-interval histograms; default output unchanged; same degrees.

- [ ] T004 [US1] Add `rhythm` ("whole number 0..2, default 0, opt-in") to `zipf_melody` and the duration lists (0: {240}; 1: 64 Zipf draws after the degrees over {beat/2, beat, beat/4, 3*beat/2, 2*beat}; 2: {beat, beat/2}) in src/generators/catalog.cpp
- [ ] T005 [US1] Check steps (pairwise different histograms; rhythm 0 and absent equal; rhythm 2 alternates; rhythm 1 eighth most frequent and >= 3 values; same degree sequence; registry.param_range for 3 and -1; checkParamValue refuses 0.5) in tests/core_standalone/zipf_rhythm_check.cpp

## Phase 4: Polish

- [ ] T006 Regenerate tests/catalog/metadata.json, tests/catalog/parameter-contracts.tsv, tests/catalog/verification-matrix.json and tests/resources/generated/reference/catalog/strategies.md with their tools; fixtures.json unchanged
- [ ] T007 Build `mg_core_tests` and run the check plus `catalog.(f10_metadata|f08_params|f09_matrix|integration)` and the control-response checks for zipf_melody
- [ ] T008 Interface index and test-honesty governance checks

## Dependencies

T003 before T006; T004 before T005..T007. T002 parallel with T001.

## Implementation strategy

Single story; MVP is the whole feature.
