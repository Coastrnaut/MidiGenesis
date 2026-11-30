# Tasks: MG-268 Expressive descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `computeExpressiveDescriptors(c)` in include/midigenesis/analysis/metric_registry.h (FR-001)

## Phase 2: Foundational

- [X] T002 Declare `expressiveSpecs()`, `computeExpressiveMetrics(c)` and `melodyPhrases(c)` in src/analysis/metric_families.h; append the family to `buildRegistry()` and `computeExtendedMetrics()` in src/analysis/metric_registry.cpp (FR-001, FR-002)
- [X] T003 Extract `detail::melodyPhrases` from `phraseLengths` in src/analysis/metric_form.cpp without changing its output (test_metric_form and the oracle stay green)

## Phase 3: User Story 1 - Dynamics (P1)

**Independent test**: contour +1 / -1; dynamic range 40 vs 0 (baseline 80/127); accent consistency 1 vs 0.

- [X] T004 [US1] Write failing tests `registered`, `contourCorrelation`, `dynamicRange`, `accentConsistency` in tests/unit/test_metric_expressive.cpp (FR-001, FR-002, FR-006, SC-001)
- [X] T005 [P] [US1] Add the expressive section (own melody line, bar means, gate ratios, tempo integration, phrases, eta squared) to tests/oracles/metric_family_oracle.py (FR-005)
- [X] T006 [US1] Record the failing build to .autonomy/evidence/MG-268/red-phase-build.log
- [X] T007 [US1] Implement contour Pearson ("< 3 notes, constant velocity, constant pitch" unknown), bar-mean range ("< 2 bars with pitched notes, constant velocity" unknown) and eta-squared accent consistency ("no repeated position, or constant velocity among them" unknown) in src/analysis/metric_expressive.cpp

## Phase 4: User Story 2 - Articulation, tempo, phrase ends (P1)

**Independent test**: articulation 0.5 / 1.0 / capped 1.0; tempo deviation 1/9 and 0; phrase-end lengthening 2.0 / 1.0.

- [X] T008 [US2] Write failing tests `articulation`, `tempoDeviation`, `phraseEndLengthening` in tests/unit/test_metric_expressive.cpp
- [X] T009 [US2] Implement capped gate ratio, tick-weighted relative tempo deviation (span 0 .. end of last note) and phrase-final duration ratio (phrases with >= 3 notes) in src/analysis/metric_expressive.cpp

## Phase 5: User Story 3 - Missing data (P1)

- [X] T010 [US3] Write failing test `missingData` (constant velocity: three unknown with "constant velocity" explanation, three known; empty: all unknown; drums only: melody/pitched metrics unknown, accent consistency known) in tests/unit/test_metric_expressive.cpp (FR-003, SC-002)
- [X] T011 [US3] Write test `distinctFromBaseline` (alternating velocities: baseline velocity_range 80/127 vs range 0; off-beat consistent accents: rhythm.metric_accent_alignment negative vs consistency 1; uniform staccato: articulation_variety 0 vs ratio 0.5) in tests/unit/test_metric_expressive.cpp (FR-004)

## Phase 6: Polish

- [X] T012 Regenerate docs/metrics/metric-catalog.md and metric-registry.json; add the expressive section to docs/metrics/round2-families.md
- [X] T013 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families; save logs under .autonomy/evidence/MG-268/ (FR-005, SC-003)
- [X] T014 Commit `feat(mg-268): ...` without attribution trailers

## Dependencies

T001-T003 → US1 → US2 → US3 → polish; test tasks T004/T008/T010 written before T006 (red build).

## Parallel opportunities

T005 alongside T004.

## Implementation strategy

MVP = US1 dynamics descriptors; then articulation/tempo/phrase ends; then missing-data and non-redundancy evidence.

## Phase 7: Convergence

- [X] T015 Add test `accentPositionsPerMeter` (two 3/4 bars accenting the downbeat and two 4/4 bars accenting beats 2-4: per-meter positions give consistency 1) in tests/unit/test_metric_expressive.cpp per Spec Edge Cases (partial)
