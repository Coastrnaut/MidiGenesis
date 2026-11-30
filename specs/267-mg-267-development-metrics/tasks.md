# Tasks: MG-267 Development metrics

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `developmentCellClasses`, `motifReturnTicks`, `computeDevelopmentDescriptors` in include/midigenesis/analysis/metric_registry.h (FR-003)

## Phase 2: Foundational

- [X] T002 Declare `developmentSpecs()` and `computeDevelopmentMetrics(c)` in src/analysis/metric_families.h; append the family to `buildRegistry()` and `computeExtendedMetrics()` in src/analysis/metric_registry.cpp (FR-001, FR-002)

## Phase 3: User Story 1 - Motif development (P1)

**Independent test**: developed fixture classes repeat, inversion, retrograde, retrograde_inversion, augmentation, diminution, variation, other; edit distance 2.125; diversity 7; shuffled 3.875 and 0.

- [X] T003 [US1] Write failing tests `registered` (family, category melody, kinds), `knownTransforms` (one fixture per class), `developedVsShuffled` in tests/unit/test_metric_development.cpp (FR-001, FR-002, FR-007, SC-001, SC-002)
- [X] T004 [P] [US1] Add the development section (own cells, classes, Levenshtein, returns, windows) to tests/oracles/metric_family_oracle.py (FR-006)
- [X] T005 [US1] Record the failing build to .autonomy/evidence/MG-267/red-phase-build.log
- [X] T006 [US1] Implement cells ("cell j = iv[4j..4j+3], ioi[4j..4j+3], full cells only"), class priority, Levenshtein edit distance and diversity in src/analysis/metric_development.cpp

## Phase 4: User Story 2 - Return, novelty, balance (P1)

**Independent test**: return timing 14/3, novelty 23/32, balance 0.4375; shuffled unknown, 1, 0; repeat-only melody balance 0.

- [X] T007 [US2] Write failing tests `returnNoveltyBalance` and `repeatOnly` in tests/unit/test_metric_development.cpp
- [X] T008 [US2] Implement sliding motif returns (mean gap in quarter notes), sliding-window novelty ("p = 1..n-4") and balance ("4 r (1 - r)", kind conformance) in src/analysis/metric_development.cpp

## Phase 5: User Story 3 - Unknowns (P2)

- [X] T009 [US3] Write failing test `unknownHandling` (empty, fewer than two cells, motif without return, fewer than two windows) in tests/unit/test_metric_development.cpp (FR-004)
- [X] T010 [US3] Write test `distinctFromBaseline` (developed fixture: baseline melody.motif_recurrence vs development diversity; inversion-only melody: no recurring 4-gram yet related cells) in tests/unit/test_metric_development.cpp (FR-005)

## Phase 6: Polish

- [X] T011 Regenerate docs/metrics/metric-catalog.md and metric-registry.json; add the development section to docs/metrics/round2-families.md
- [X] T012 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families; save logs under .autonomy/evidence/MG-267/ (FR-006, SC-003)
- [X] T013 Commit `feat(mg-267): ...` without attribution trailers

## Dependencies

T001-T002 → US1 → US2 → US3 → polish; test tasks T003/T007/T009 written before T005 (red build).

## Parallel opportunities

T004 alongside T003.

## Implementation strategy

MVP = US1 transformation recognition; then returns/novelty/balance; then unknowns and non-redundancy evidence.

## Phase 7: Convergence

- [X] T014 Add test `palindromicPriority` (motif +2 -2 -2 +2: its retrograde equals its inversion and is classified inversion by priority) in tests/unit/test_metric_development.cpp per Spec Edge Cases (partial)
- [X] T015 Extend `distinctFromBaseline` with the developed fixture (baseline melody.motif_recurrence recorded next to diversity 7, the two disagreeing on the inversion-only melody) in tests/unit/test_metric_development.cpp per T010 (partial)
