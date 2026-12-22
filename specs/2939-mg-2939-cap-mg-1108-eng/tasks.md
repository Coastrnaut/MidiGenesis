# Tasks: Minor mode on unseen minor plans (MG-2939)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/minor-mode-check.md
**Tests**: the feature is a check; its planted runs are its tests.

## Phase 1: Setup

- [X] T001 Declare `realisePlanThroughMgl(const ai::SongPlan&, std::uint64_t seed)` in include/midigenesis/evolution/comparative_benchmark.h and make `viaMgl` call it in src/evolution/comparative_benchmark.cpp (same body, no output change)
- [X] T002 Register `core.r6_minor_mode_unseen` (program r6_minor_mode_unseen_check, mg_core) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Write five original minor plans (harmonic i iv V i, borrowed i IV bVII i, diatonic i iv v i, relative-major limitation i VI III VII, drone without harmony) with rule, raised degree and seeds [1, 6] (schema `midigenesis.r6.minor_mode_plans.v1`; "key scale `minor`") in tests/r6/minor_mode/plans.json
- [X] T004 Read and validate the fixture (`plans.bad_json`, `plans.rule`, `plans.raised`, `plans.seeds`, `plans.plan`) in tests/r6/minor_mode/minor_mode_check.cpp

## Phase 3: User Story 1 - Raised degrees only where asked (P1)

- [X] T005 [US1] Measure the raised third, sixth and seventh shares overall and outside containing chords, and read keyVerdictNotesOnly, in tests/r6/minor_mode/minor_mode_check.cpp
- [X] T006 [US1] Apply `raised_where_asked` and `diatonic_minor` per song and print one line per song in tests/r6/minor_mode/minor_mode_check.cpp

## Phase 4: User Story 2 - Drones may stay undecided (P1)

- [X] T007 [US2] Apply `tonic_only_allowed` (met, or ambiguous/third_poor with the declared tonic; raised third < 0.01) in tests/r6/minor_mode/minor_mode_check.cpp

## Phase 5: User Story 3 - Seed-ranked pool (P2)

- [X] T008 [US3] Build the pool (fitness descending, ties by seed; seed, fitness, SMF hash) twice over the plan's seeds and once over the next range; require equal then different in tests/r6/minor_mode/minor_mode_check.cpp

## Phase 6: Planted runs and polish

- [X] T009 Add the four planted runs of the contract and require each to be rejected in tests/r6/minor_mode/minor_mode_check.cpp
- [X] T010 Build mg_core_tests and midigenesis_studio_core; run `ctest -R "^(core\.r6_minor_mode_unseen|cli\.r6_lab_arm_minor_mode|cli\.r6_lab_arm_key_report)$"`; record the measured shares in research.md; confirm no golden changed

## Dependencies

T001-T004 first; US1 before US2 (shared measure); US3 after T004; T009 after US1-US3.

## Implementation strategy

MVP: US1; then US2, US3 and the planted runs.

## Implementation notes

- `realisePlanThroughMgl` is the former private viaMgl body, made public with no behaviour change (comparative benchmark
  output unchanged; cli.r6_lab_arm_minor_mode and cli.r6_lab_arm_key_report pass).
- ctest `^(core\.r6_minor_mode_unseen|cli\.r6_lab_arm_minor_mode|cli\.r6_lab_arm_key_report|core\.r6_mt_song)$`: 4/4 passed.
- Open point for the lead: i VI III VII reads as the relative major on every seed (relative_c_minor, diatonic_pitch_set);
  the estimator is not tuned here (FB-029 scope).
