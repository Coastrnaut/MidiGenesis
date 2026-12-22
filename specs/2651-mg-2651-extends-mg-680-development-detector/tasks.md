# Tasks: MG-2651 development checks report

**Input**: plan.md, spec.md, data-model.md, contracts/development-checks.md. Tests requested (backlog.r8_378.*).

## Phase 1: Setup

- [x] T001 Declare the contract types and functions in include/midigenesis/analysis/development_checks.h
- [x] T002 Register backlog.r8_378.ac01..ac05 (mg_core_tests mg2651_development_checks_check) in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - label check (P1)

- [x] T003 [US1] Implement checkPlantedLabel (finding holding the labelled onset in the labelled track, nearest start; mismatches missing|type|locator|semitones|note_change) in src/analysis/development_checks.cpp
- [x] T004 [P] [US1] Test ac01 (correct label none; wrong type, bar, semitones, ids named; no finding missing) in tests/core_standalone/mg2651_development_checks_check.cpp

## Phase 3: User Story 2 - album trace (P1)

- [x] T005 [US2] Implement traceAlbums (whole hits; false hits within/across; rates null when "no unlabelled songs") in src/analysis/development_checks.cpp
- [x] T006 [P] [US2] Test ac02 (four songs, two albums, planted unlabelled copy across) in tests/core_standalone/mg2651_development_checks_check.cpp

## Phase 4: User Story 3 - error beside chance (P2)

- [x] T007 [US3] Implement detectionError with RandomStream(seed), one `rng.range(-5, 5)` per statement, pitches clamped 0..127 in src/analysis/development_checks.cpp
- [x] T008 [P] [US3] Test ac03 (rates, chance block, same seed byte-identical JSON) in tests/core_standalone/mg2651_development_checks_check.cpp

## Phase 5: User Story 4 - static claim (P2)

- [x] T009 [US4] Implement developmentChecksJson with claim {kind static, fixture non-empty, evidence} and error development.checks.scope in src/analysis/development_checks.cpp
- [x] T010 [P] [US4] Test ac04 (claim block present; empty fixture refused) in tests/core_standalone/mg2651_development_checks_check.cpp

## Phase 6: User Story 5 - inversion class (P2)

- [x] T011 [US5] Implement detectInversions (mirror 2*first - p, error development.checks.inversion_range) in src/analysis/development_checks.cpp
- [x] T012 [P] [US5] Test ac05 (inverted hit at bar 9; MG-680 JSON unchanged by the call) in tests/core_standalone/mg2651_development_checks_check.cpp

## Phase 7: Polish

- [ ] T013 Build mg_core_tests; run backlog.r8_378.* and core.r6_development_detector; plant each check disabled and see its test fail; restore; regenerate the interface index for the new schema literal

## Dependencies

T001 first; each story's implementation before its test; T013 last. Stories independent.
