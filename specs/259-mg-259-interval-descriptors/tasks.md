# Tasks: MG-259 Interval descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Make the registry-count assertion in tests/unit/test_metric_pitch.cpp family-relative (count of `pitch` entries == 6, total >= 45) so later families do not break it

## Phase 2: Foundational

- [X] T002 Declare `melodyLineOf`, `longestNonOverlappingRepeat`, `intervalSpecs`, `computeIntervalMetrics` in src/analysis/metric_families.h

## Phase 3: User Story 1 - Precise melodic motion (P1)

**Independent test**: toy melody 60 62 64 60 67 65 63 63 62 60 gives 22/9, 1/9, 3/7, 1, 1, 0.5 exactly; motif x3 gives repeat 4.

- [X] T003 [US1] Write failing tests `registered`, `toyMelodyExact`, `longestRepeatMotif`, `transpositionInvariance` in tests/unit/test_metric_interval.cpp
- [X] T004 [P] [US1] Add the interval section (independent repeat algorithm: binary search on length) to tests/oracles/metric_family_oracle.py
- [X] T005 [US1] Record the failing build to .autonomy/evidence/MG-259/red-phase-build.log
- [X] T006 [US1] Implement mean_abs ("min(1, raw/12)"), leap_ratio, contour_reversal_rate, longest_repeat ("raw / floor(n/2)", first 4096 intervals), transition_entropy ("raw / log2 25") in src/analysis/metric_interval.cpp; append to the registry and computeExtendedMetrics in src/analysis/metric_registry.cpp

## Phase 4: User Story 2 - Gap fill (P1)

- [X] T007 [US2] Write failing test `distinctFromBaseline` (contour and leap fixtures) in tests/unit/test_metric_interval.cpp
- [X] T008 [US2] Implement gap_fill (unknown when "no leap followed by another interval") in src/analysis/metric_interval.cpp

## Phase 5: User Story 3 - Monophonic policy and unknowns (P2)

- [X] T009 [US3] Write failing tests `monophonicPolicy`, `unknownHandling` in tests/unit/test_metric_interval.cpp
- [X] T010 [US3] Implement `melodyLineOf` with the baseline policy in src/analysis/metric_interval.cpp and document it in each spec's scope

## Phase 6: Polish

- [X] T011 Regenerate docs/metrics/metric-catalog.md and metric-registry.json; add the interval section to docs/metrics/round2-families.md
- [X] T012 Run full native gates into .autonomy/evidence/MG-259/ (baseline 0 differences, oracle 0 mismatches)
- [X] T013 Commit `feat(mg-259): ...` without attribution trailers

## Dependencies

T001-T002 → US1 → US2 → US3 → polish; T003/T007/T009 written together before T005.

## Parallel opportunities

T004 alongside T003.

## Implementation strategy

MVP = US1 (five descriptors + oracle), then gap fill, then policy/unknown hardening.
