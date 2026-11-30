# Tasks: MG-266 Form and recurrence metrics

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `kFormMaxBars`, `formSelfSimilarityMatrix`, `formNoveltyCurve`, `phraseLengths`, `computeFormDescriptors` in include/midigenesis/analysis/metric_registry.h (FR-003)

## Phase 2: Foundational

- [X] T002 Declare `formSpecs()` and `computeFormMetrics(c)` in src/analysis/metric_families.h; append the family to `buildRegistry()` and `computeExtendedMetrics()` in src/analysis/metric_registry.cpp (FR-001, FR-002)

## Phase 3: User Story 1 - Repetition in blocks (P1)

**Independent test**: AABA mean 0.4 / coverage 0.75 / recurrence 0.75; transposed AABA identical; shuffled (a0 b0 a0 a3 b3 b1 a1 a3 a2 a3 a1 a2 a0 b2 a2 a1) mean 0.4 / coverage 0 / recurrence 0.75.

- [X] T003 [US1] Write failing tests `registered` (family, category, kind descriptor), `aabaVsShuffled`, `transpositionInvariant`, `identicalRun` in tests/unit/test_metric_form.cpp (FR-001, FR-004, FR-009, SC-001, SC-002)
- [X] T004 [P] [US1] Add the form section (own bar material, own matrix, own block scan, novelty, phrases) to tests/oracles/metric_family_oracle.py (FR-008)
- [X] T005 [US1] Record the failing build to .autonomy/evidence/MG-266/red-phase-build.log
- [X] T006 [US1] Implement bar material ("slot = floor((start - barStart) / (ppq / 4) + 0.5), rel = pitch - lowest pitch starting in bar"), Jaccard matrix capped at 256 bars, mean similarity, diagonal block coverage ("min(R, k) >= 2", covering both occurrences) and recurrence (">= 0.75") in src/analysis/metric_form.cpp

## Phase 4: User Story 2 - Section contrast and boundary novelty (P1)

**Independent test**: AABA section contrast 2.3/3, novelty curve 0 / 0.6 / 0.6 at bars 4 / 8 / 12, boundary novelty 0.4; shuffled 1/6.

- [X] T007 [US2] Write failing test `sectionsAndNovelty` in tests/unit/test_metric_form.cpp (FR-009)
- [X] T008 [US2] Implement consecutive-section contrast and 2+2-bar checkerboard novelty ("2 <= i <= B-2") plus `formNoveltyCurve` in src/analysis/metric_form.cpp

## Phase 5: User Story 3 - Phrase lengths (P2)

- [X] T009 [US3] Write failing test `phraseLengthDistribution` (4,4,4,4 -> 0 bits; 4,4,8,2 -> 1.5 bits; `phraseLengths` values) in tests/unit/test_metric_form.cpp
- [X] T010 [US3] Implement phrases on `melodyLineOf` ("onset - max end so far >= ticksPerBeat(bar of onset)") and entropy of floor(x + 0.5) quarter-note lengths in src/analysis/metric_form.cpp

## Phase 6: User Story 4 - Cap and unknowns (P2)

- [X] T011 [US4] Write failing tests `quadraticCap` (2,000 bars: matrix 256 x 256, explanation mentions the cap, < 1 s) and `unknownHandling` (empty, one bar, drums only, no sections, one phrase) in tests/unit/test_metric_form.cpp (FR-005, FR-006, SC-003)
- [X] T012 [US4] Write test `distinctFromBaseline` (transposed repeat: longform.repetition_balance 0 vs coverage 1; same density sections with different material: arrangement.section_contrast 0 vs form contrast > 0) in tests/unit/test_metric_form.cpp (FR-007)

## Phase 7: Polish

- [X] T013 Regenerate docs/metrics/metric-catalog.md and metric-registry.json; add the form section to docs/metrics/round2-families.md
- [X] T014 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families; save logs under .autonomy/evidence/MG-266/ (FR-008, SC-004)
- [X] T015 Commit `feat(mg-266): ...` without attribution trailers

## Dependencies

T001-T002 → US1 → US2 → US3 → US4 → polish; test tasks T003/T007/T009/T011 written before T005 (red build).

## Parallel opportunities

T004 alongside T003.

## Implementation strategy

MVP = US1 similarity matrix and repetition; then sections/novelty; then phrases; then cap and non-redundancy evidence.

## Phase 8: Convergence

- [X] T016 Add test `sectionOrderAndOverlap` (sections declared in reverse order give the same contrast as sorted; an overlapping section is evaluated over its own bars) in tests/unit/test_metric_form.cpp per Spec Edge Cases (partial)
- [X] T017 Add test `swingTempoMeterInvariance` (metadata analysis.swing and a tempo change leave all six values unchanged; AABA in 3/4 bars with the same material gives the same values) in tests/unit/test_metric_form.cpp per Spec Edge Cases (partial)
