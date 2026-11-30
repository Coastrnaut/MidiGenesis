# Tasks: MG-273 Metric calibration

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `CalibrationSplit`, `CalibrationReference`, `TargetDistribution`, `CalibrationProfile`, `Perturbation`, `SweepRow`, `SensitivitySweep` and the functions of contracts/calibration-api.md in include/midigenesis/analysis/calibration.h (FR-001..FR-005, FR-008)

## Phase 2: Foundational

- [X] T002 Add `metric_tool calibrate` printing `calibrationReportJson(calibrateMetrics(syntheticCalibrationSet()))` in tests/tools/metric_tool.cpp (FR-008)
- [X] T003 [P] Write the independent oracle tests/oracles/calibration_oracle.py (stdlib only): for every target recompute known counts, q10..q90 with `statistics.quantiles(method="inclusive")` / min / max for n < 2 edge, band [q10 - 0.02, q90 + 0.02] clamped, sufficient = known >= 5, held-out inside/coverage, pooled coverage; print "<n> targets, 0 mismatches"; register CTest `oracle.metric_calibration` (PASS_REGULAR_EXPRESSION "targets, 0 mismatches") in tests/CMakeLists.txt (FR-002, FR-003)

## Phase 3: User Story 1 - Style-specific target distributions (P1)

**Independent test**: calibrate the built-in set; every (style, symbolic metric) has a band or "insufficient"; confidences in [0, 1) ; provenance labels present; deterministic.

- [X] T004 [US1] Write failing tests `referenceSetLabelled` (3 styles x 12 pieces, unique ids, 9 calibration + 3 held-out per style, held-out = variant % 4 == 3, provenance contains "synthetic original" and "no human ratings"), `targetsForEverySymbolicMetric` (3 x symbolic count targets, audio ids in notCalibrated), `quantileDefinition` (quantile7 on {1,2,3,4} p=0.1 -> 1.3, p=0.5 -> 2.5; single value), `bandAndConfidence` (low = clamp(q10 - 0.02), high = clamp(q90 + 0.02); 0 <= confidence < 1; insufficient when known < 5), `unknownValuesExcluded`, `deterministicReport` in tests/unit/test_calibration.cpp (FR-001, FR-002, FR-003, SC-001, SC-004)

## Phase 4: User Story 2 - Held-out check (P1)

- [X] T005 [US2] Write failing tests `heldOutDoesNotMoveBands` (replace a held-out piece with an empty composition: every band, quantile and confidence identical; coverage may change), `heldOutCoverageReported` (per-target counts consistent; pooled coverage in 0..1), `duplicateReferenceRefused` ("calibration.duplicate_reference", also same id in both splits), `emptyReferenceRefused` ("calibration.empty_reference" for no references and for a style with held-out pieces only) in tests/unit/test_calibration.cpp (FR-003, FR-006, SC-002)

## Phase 5: User Story 3 - No maximize-everything objective (P1)

- [X] T006 [US3] Write failing tests `fitTwoSided` (fit 1 inside, decreasing above and below; formula max(0, 1 - d / max(0.1, w)); unknown -> nullopt; insufficient -> nullopt), `maximumVectorFitsWorse` (mean fit over banded targets at value 1.0 < mean fit at q50, per style; every target with high < 1 has fit(1.0) < 1), `interpretCalibratedFallsBack` (calibrated band used when sufficient; advisory range otherwise; styleTargets() unchanged) in tests/unit/test_calibration.cpp (FR-004, FR-007, SC-003)

## Phase 6: User Story 4 - Sensitivity sweeps (P2)

- [X] T007 [US4] Write failing tests `transposeSweep` (pitch.class_entropy_weighted, interval.* known metrics invariant; step count = steps + 1), `velocitySweep` (pitch.* invariant; at least one expressive.* sensitive), `thinSweep` (at least one sensitive metric), `sweepBadOptions` ("calibration.bad_options" for 0 and 13 steps), `sweepDoesNotMutate` (input composition JSON identical) in tests/unit/test_calibration.cpp (FR-005, FR-006)
- [X] T008 Record the failing build to .autonomy/evidence/MG-273/red-phase-build.log
- [X] T009 Implement src/analysis/calibration.cpp per spec Clarifications and research.md reference design (symbolic metric vector via computeMetrics + detail::computeFamilyMetrics per registry family, excluding audio; reference builders; quantile7; distributions; band; confidence; coverage; fit; interpretation; sweeps; JSON report)

## Phase 7: Polish

- [X] T010 [P] Add docs/metrics/calibration.md (method, labels, measured summary from `metric_tool calibrate`, limitations, no human data) and a pointer section in docs/metrics/round2-families.md
- [X] T011 [P] Record S110 Hyndman and Fan 1996 in docs/research/sources.json, docs/research/source-register.md (MG-273 row) and docs/research/round2-musical-intelligence.md; run `python -I scripts/research_check.py`
- [X] T012 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, oracle.metric_calibration and all metric suites; save logs under .autonomy/evidence/MG-273/ (SC-005)
- [X] T013 Commit `feat(mg-273): ...` without attribution trailers

## Dependencies

T001 -> T002 -> tests T004..T007 (T003 parallel) -> T008 red build -> T009 -> polish (T010, T011 parallel) -> T012 -> T013.

## Parallel opportunities

T003 alongside T004..T007; T010 alongside T011.

## Implementation strategy

MVP = US1 distributions; then held-out check; then two-sided fit; then sweeps.

## Phase 8: Convergence

- [X] T014 Extend `heldOutDoesNotMoveBands` in tests/unit/test_calibration.cpp with a removal case (drop one held-out piece: every band, quantile and confidence identical; heldOutPieces one lower) per US2/AC1 (partial)
