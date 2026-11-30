# Tasks: MG-261 Voice-leading descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `voiceLeadingAssignmentCost`, `StyleTarget`, `styleTargets`, `styleNames`, `findStyleTarget`, `TargetFit`, `targetFitName`, `interpretMetric`, `styleFrom` in include/midigenesis/analysis/metric_registry.h (assignment: "nullopt when either set is empty")

## Phase 2: Foundational

- [X] T002 Declare `voiceSpecs()` and `computeVoiceMetrics(c)` in src/analysis/metric_families.h

## Phase 3: User Story 1 - How chords move (P1)

**Independent test**: inversion fixture cost 0 vs baseline 1 - 4/12; CEG -> CFA = 3; DP == brute force on 200+ generated pairs; outer contrary and parallel hand counts.

- [X] T003 [US1] Write failing tests `registered`, `assignmentCostMatchesBruteForce`, `assignmentCostVsBaselineSmoothness`, `outerContraryAndParallels` in tests/unit/test_metric_voice.cpp
- [X] T004 [P] [US1] Add the voice section with exhaustive permutation assignment to tests/oracles/metric_family_oracle.py
- [X] T005 [US1] Record the failing build to .autonomy/evidence/MG-261/red-phase-build.log
- [X] T006 [US1] Implement the sonority stream, bitmask-DP assignment cost, outer contrary motion and parallel perfect rate in src/analysis/metric_voice.cpp; append family to the registry and computeExtendedMetrics in src/analysis/metric_registry.cpp

## Phase 4: User Story 2 - Order, spacing, tendency tones (P1)

**Independent test**: crossing 1/4; spacing 0.5 (bass gap alone not wide); unresolved tendency 1/4.

- [X] T007 [US2] Write failing tests `crossingRate`, `spacingWideRate`, `unresolvedTendencyTones`, `transpositionInvariance` in tests/unit/test_metric_voice.cpp
- [X] T008 [US2] Implement crossing (median-ordered tracks, ties skipped), spacing (gap > 12 above the lowest pitch), tendency tones (tonic+11 up a semitone; dominant-seventh chord seventh down 1-2) in src/analysis/metric_voice.cpp

## Phase 5: User Story 3 - Style-aware interpretation (P2)

**Independent test**: parallel rate 0.5 above for common_practice, within for pop_rock; unknown style -> registry range; unknown value -> Unknown.

- [X] T009 [US3] Write failing test `styleAwareInterpretation` (and table integrity: every metric id registered, low <= high, 0..1) in tests/unit/test_metric_voice.cpp
- [X] T010 [US3] Implement the style table and interpretation in src/analysis/metric_style.cpp

## Phase 6: User Story 4 - Unknowns (P2)

- [X] T011 [US4] Write failing test `unknownHandling` (empty, drums only, monophonic line, single track, no tendency tone) in tests/unit/test_metric_voice.cpp
- [X] T012 [US4] Ensure unknown rules per data-model.md in src/analysis/metric_voice.cpp

## Phase 7: Polish

- [X] T013 Regenerate docs/metrics/metric-catalog.md and metric-registry.json (`metric_tool write-docs docs/metrics`); add the voice section and style table to docs/metrics/round2-families.md
- [X] T014 Run native gates (Debug, Release, core-only) with core.metric_baseline, benchmark.round1_baseline and oracle.metric_families green
- [X] T015 Commit `feat(mg-261): ...` without attribution trailers

## Dependencies

T001-T002 → US1 → US2 → US3 → US4 → polish; T003/T007/T009/T011 are written together before T005 (one red build).

## Parallel opportunities

T004 alongside T003.

## Implementation strategy

MVP = US1 (assignment cost with brute-force oracle); then part-writing descriptors; then styles; then unknown hardening.
