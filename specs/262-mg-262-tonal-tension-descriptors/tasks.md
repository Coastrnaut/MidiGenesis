# Tasks: MG-262 Tonal tension descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `TensionWindow` and `tonalTensionCurve(c)` in include/midigenesis/analysis/metric_registry.h ("non-empty bars, bar order")
- [X] T002 Extend `metric_tool dump` with `ppq`, `meters`, `key_changes` and section `start_bar`/`bars`/`tension` (additive) in tests/tools/metric_tool.cpp

## Phase 2: Foundational

- [X] T003 Declare `tensionSpecs()` and `computeTensionMetrics(c)` in src/analysis/metric_families.h

## Phase 3: User Story 1 - Dispersion, distance to key, centroid motion (P1)

**Independent test**: C-major triad bars I 0, IV/V 1/3, F# 1.2879; C+G 0.0341 vs C+F# 1.0 with equal entropy; transposition invariance.

- [X] T004 [US1] Write failing tests `registered`, `knownChordDistances`, `dispersionVsEntropy`, `centroidMotion`, `keyChangesAndMeters`, `transpositionInvariance` in tests/unit/test_metric_tension.cpp
- [X] T005 [P] [US1] Add the tension section (own bar windows from the dumped meter map, own circle-of-fifths geometry) to tests/oracles/metric_family_oracle.py
- [X] T006 [US1] Record the failing build to .autonomy/evidence/MG-262/red-phase-build.log
- [X] T007 [US1] Implement bar windows, centroid, dispersion, key distance (minor-type list "minor, aeolian, harmonic_minor, melodic_minor, dorian, phrygian, locrian"), centroid motion and `tonalTensionCurve` in src/analysis/metric_tension.cpp; append family in src/analysis/metric_registry.cpp

## Phase 4: User Story 2 - Planned vs measured curve, resolution lag (P1)

**Independent test**: I-V7-I rise/fall in 12 keys; correlation > 0.9 / < -0.9; lag (2 + 1)/2 = 1.5 with one censored section.

- [X] T008 [US2] Write failing tests `cadenceRiseAndFallAllKeys`, `curveCorrelation`, `resolutionLag` in tests/unit/test_metric_tension.cpp
- [X] T009 [US2] Implement the proxy "(keyDistance / 2 + dispersion) / 2", curve correlation and resolution lag (midpoint threshold, tolerance 1e-12, censoring) in src/analysis/metric_tension.cpp

## Phase 5: User Story 3 - Limits and provenance (P2)

- [X] T010 [US3] Write failing test `proxyWordingAndNoPerceptionClaim` (formula/direction mention "proxy"; no "perceived"/"emotion"/"better") in tests/unit/test_metric_tension.cpp
- [X] T011 [US3] Document sources, legal review and limitations in docs/metrics/round2-families.md (tension section)

## Phase 6: User Story 4 - Unknowns (P2)

- [X] T012 [US4] Write failing test `unknownHandling` (empty, drums only, single bar, < 3 sections, flat plan) in tests/unit/test_metric_tension.cpp
- [X] T013 [US4] Ensure unknown rules per data-model.md in src/analysis/metric_tension.cpp

## Phase 7: Polish

- [X] T014 Regenerate docs/metrics/metric-catalog.md and metric-registry.json
- [X] T015 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families
- [X] T016 Commit `feat(mg-262): ...` without attribution trailers

## Dependencies

T001-T003 → US1 → US2 → US3 → US4 → polish; all test tasks (T004, T008, T010, T012) written before T006.

## Parallel opportunities

T005 alongside T004; T011 alongside implementation.

## Implementation strategy

MVP = US1 geometry and curve; then plan comparison; then provenance docs; then unknown hardening.

## Phase 8: Convergence

- [X] T017 Name all five tension specs a tonal tension proxy (direction text) in src/analysis/metric_tension.cpp and drop the three-metric exemption in tests/unit/test_metric_tension.cpp per US3/AC1 (partial)
