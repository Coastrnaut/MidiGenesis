# Tasks: MG-283 Preference modeling

**Input**: Design documents from `specs/283-mg-283-preference-modeling/`
**Tests**: requested (test-first)

## Phase 1: Setup

- [X] T001 Record existing scope (MG-093 sessions, MG-094 model, MG-274 decision), decisions and register sources S039, S036 in specs/283-mg-283-preference-modeling/research.md (FR-010)

## Phase 2: Foundational

- [X] T002 Declare Provenance, Comparison ("a, b 1..128 chars, a != b", "outcome 1 | 0 | -1", "genre 0..64 chars"), GenrePreference ("rating -2..2; 0 = unset"), FitOptions ("l2 > 0", "maxIterations 1..1000"), ItemStrength, PreferenceFit, PreferenceStore, RankedCandidate, CandidateRanking and the contract API in include/midigenesis/analysis/preference.h (FR-001..FR-009)
- [X] T003 Write tests/unit/test_preference_model.cpp before the implementation (labelled synthetic fixtures only)
- [X] T004 Build the test against the missing implementation and record .autonomy/evidence/MG-283/red-phase-build.log

## Phase 3: User Story 1 - Regularized ranking with sufficiency (P1)

- [X] T005 [US1] Test slots `twoItemClosedFormOracle`, `regularizationShrinksAndKeepsSeparationFinite`, `recoversKnownSyntheticRanking`, `reportsInsufficiency` in tests/unit/test_preference_model.cpp (FR-003..FR-005, FR-008, SC-001, SC-002)
- [X] T006 [US1] Implement comparison validation, the penalized Newton fit, standard errors, connectivity, sufficiency, data labels, preferenceProbability, fitToJson and syntheticComparisons in src/analysis/preference.cpp (FR-003..FR-005, FR-008)

## Phase 4: User Story 3 - Reset, export, no upload (P1)

- [X] T007 [US3] Test slots `storeResetExportNoUpload` and `listeningSessionBridge` in tests/unit/test_preference_model.cpp (FR-001, FR-002, FR-007, SC-003)
- [X] T008 [US3] Implement PreferenceStore (add, import session, reset, resetGenre, exportJson with "upload": "never", importJson, saveLocal, loadLocal) in src/analysis/preference.cpp (FR-001, FR-002, FR-007, FR-010)

## Phase 5: User Story 2 - Genre preferences (P2)

- [X] T009 [US2] Test slots `errorsAndGenreFilter` and `candidateRankingWithGenrePreference` in tests/unit/test_preference_model.cpp (FR-006, FR-009, SC-004)
- [X] T010 [US2] Implement genre ratings, the genre-filtered fit and rankCandidates in src/analysis/preference.cpp (FR-006)

## Phase 6: Polish

- [X] T011 [P] Write docs/metrics/preferences.md and an MG-283 note in docs/research/round2-musical-intelligence.md
- [X] T012 Verify: configure, build Debug and Release, ctest Release `preference_model|audio_listening|metric|protocol`, core-only build and `preference|core` tests; save .autonomy/evidence/MG-283/feature-check.log
- [X] T013 Tick tasks and commit `feat(mg-283): ...` with the evidence logs

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T008 -> T010 -> T012 -> T013; test slots written in T003; T011 parallel.

## Parallel example

T011 (docs) alongside T006..T010.

## Implementation strategy

MVP = US1 + US3 (ranking with honest sufficiency, local-only store); US2 adds genre preferences. One commit.
