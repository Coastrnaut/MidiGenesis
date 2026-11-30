# Tasks: MG-287 Metric validity study

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/metric-validity-api.md](contracts/metric-validity-api.md)

Test-first: tests are written before the implementation and a red build log is recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-287`); confirm inputs: `analysis::syntheticCalibrationSet` (include/midigenesis/analysis/calibration.h), MG-286 report docs/benchmarks/round2-comparative-tuning.json

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/unit/test_metric_validity.cpp`: hand values for Spearman and Kendall tau-b (with ties), undefined on constant input and n < 3, Krippendorff alpha = 1 for identical raters and near 0 for independent synthetic raters, synthetic correlation recovery (>= 95/100) and null coverage (>= 85/100), labelled synthetic human-validity report, blocked status, small known-groups and gaming runs, determinism (FR-001..FR-007)
- [X] T003 [P] Write `tests/oracles/validity_stats_oracle.py` (stdlib) and register `oracle.validity_statistics` with `validity_tool` and `metrics.validity_report` in `tests/CMakeLists.txt` (SC-001, FR-007)
- [X] T004 Declare the API in `include/midigenesis/analysis/metric_validity.h`; record `.autonomy/evidence/MG-287/red-phase-build.log`

## Phase 3: User Story 1 - Human correlation and reliability tooling (P1)

- [X] T005 [US1] Implement `spearman`, `kendallTauB`, `correlate`, `krippendorffAlpha` in `src/analysis/metric_validity.cpp` (FR-001, FR-002)
- [X] T006 [US1] Implement `metricHumanValidity` (rater mean, Holm across metrics per scale, provenance label) and the blocked status in the report (FR-003, FR-006)

## Phase 4: User Story 2 - Validity evidence without humans (P1)

- [X] T007 [US2] Implement `invarianceChecks` (tempo x1.3 invariant <= 1e-9; velocity x0.82 invariant except accent alignment <= 0.05) (FR-004, FR-005)
- [X] T008 [US2] Implement `degrade` and `knownGroups` (expected lower: O4, O5, leap recovery, chord-tone ratio; expected unchanged: O1, O2, O3, accent alignment; pass = >= 70% expected direction, p <= 0.05, r sign) (FR-004, FR-005)
- [X] T009 [US2] Implement `gamingProbe` (random mutation, 40 proposals, six pieces; gameable >= 0.10 gain with others <= -0.02) and `rankStability` (seed tau-b, 1000 prompt bootstraps) (FR-004, FR-005)
- [X] T010 [US2] Implement `runValidityStudy`, `reportToJson` and `tests/tools/validity_tool.cpp` (`run`, `check`, `stats`) (FR-007)

## Phase 5: Polish

- [X] T011 Generate `docs/metrics/validity-study.json` and write `docs/metrics/validity-study.md` (results, failures, uncertainty, blocked human parts) (SC-003)
- [X] T012 [P] Add the MG-287 step to `tests/core_standalone/evaluation_check.cpp`
- [X] T013 [P] Register S117 Spearman, S118 Kendall, S119 Cronbach and Meehl in `docs/research/sources.json`, `source-register.md`, `round2-musical-intelligence.md`; run `python -I scripts/research_check.py`
- [X] T014 Build Debug/Release, targeted Release ctest, core-only preset; save `.autonomy/evidence/MG-287/feature-check.log`

## Dependencies

T001 -> T002..T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011; T012, T013 parallel; T014 last.

## Parallel example

T002 and T003 (different files); T012 and T013.

## Implementation strategy

MVP = US1 tooling (verified statistics), then the no-human evidence (US2) and the committed report.

## Phase 6: Convergence

- [X] T015 Compare validity_tool run output from Debug and Release builds byte for byte and record it in .autonomy/evidence/MG-287/feature-check.log per FR-007 (partial)
- [X] T016 Document in specs/287-mg-287-metric-validity-study/contracts/metric-validity-api.md that seed rank agreement is Kendall tau-a over arm pairs with ties counted as 0 (tau-b is undefined for two arms) per Clarifications rank stability (partial)
