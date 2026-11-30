# Tasks: MG-263 Rhythmic descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `RhythmSettings`, `rhythmSettingsFrom`, `computeRhythmDescriptors`, `metricLevel`, `interOnsetHistogram` in include/midigenesis/analysis/metric_registry.h (swing "valid 0 < swing < 1; 0.5 = straight")
- [X] T002 Extend `metric_tool dump` with the composition `metadata` map (additive) in tests/tools/metric_tool.cpp

## Phase 2: Foundational

- [X] T003 Declare `rhythmSpecs()` and `computeRhythmMetrics(c, settings)` in src/analysis/metric_families.h

## Phase 3: User Story 1 - Meter-aware syncopation and accents (P1)

**Independent test**: LHL 0 and 11/7 (4/4), 1.2 (3/4), 0 vs 1/3 (3/4 vs 6/8); accent r 0.904534 vs baseline 0.5; metricLevel tables.

- [X] T004 [US1] Write failing tests `registered`, `metricLevels`, `lhlSyncopationAcrossMeters`, `metricAccentAlignment` in tests/unit/test_metric_rhythm.cpp
- [X] T005 [P] [US1] Add the rhythm section (own hierarchy, own deswing/quantization, own LHL loop) to tests/oracles/metric_family_oracle.py
- [X] T006 [US1] Record the failing build to .autonomy/evidence/MG-263/red-phase-build.log
- [X] T007 [US1] Implement grid mapping, `metricLevel`, LHL syncopation and accent alignment in src/analysis/metric_rhythm.cpp; append family in src/analysis/metric_registry.cpp

## Phase 4: User Story 2 - Distribution descriptors (P1)

**Independent test**: onset entropy 2 bits; IOI histogram {2: 7}, median 0.5; durations 1.5 bits; similarity 0.875 vs baseline 2/3; tempo invariance.

- [X] T008 [US2] Write failing tests `onsetEntropy`, `interOnsetHistogramAndMedian`, `durationEntropy`, `patternSimilarity`, `tempoInvariance` in tests/unit/test_metric_rhythm.cpp
- [X] T009 [US2] Implement onset entropy, IOI histogram/median, duration entropy (clamp "min 1, max 64" sixteenths) and pattern similarity (first 256 non-empty bars) in src/analysis/metric_rhythm.cpp

## Phase 5: User Story 3 - Swing (P2)

- [X] T010 [US3] Write failing test `swingDeclaredAndUndeclared` (declared 2/3 equals straight on all six; undeclared histogram {1: 3, 3: 4}, median 0.75; invalid values ignored) in tests/unit/test_metric_rhythm.cpp
- [X] T011 [US3] Implement deswing and metadata parsing in src/analysis/metric_rhythm.cpp

## Phase 6: User Story 4 - Unknowns (P2)

- [X] T012 [US4] Write failing test `unknownHandling` (empty, single note, < 3 onsets) in tests/unit/test_metric_rhythm.cpp
- [X] T013 [US4] Ensure unknown rules per data-model.md in src/analysis/metric_rhythm.cpp

## Phase 7: Polish

- [X] T014 Regenerate docs/metrics/metric-catalog.md and metric-registry.json; add the rhythm section to docs/metrics/round2-families.md
- [X] T015 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families
- [X] T016 Commit `feat(mg-263): ...` without attribution trailers

## Dependencies

T001-T003 → US1 → US2 → US3 → US4 → polish; test tasks T004/T008/T010/T012 written before T006.

## Parallel opportunities

T005 alongside T004.

## Implementation strategy

MVP = grid + hierarchy + syncopation (US1); then distributions; then swing; then unknown hardening.

## Phase 8: Convergence

- [X] T017 Add test `meterChangeMidPiece` (4/4 bars then 3/4 bars: per-bar levels drive syncopation, pattern similarity compares only equal-length bars, onset entropy normalizes by the longest bar) in tests/unit/test_metric_rhythm.cpp per spec Edge Cases / FR-003 (partial)
