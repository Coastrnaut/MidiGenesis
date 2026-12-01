# Tasks: MG-502 Compare metrics

**Input**: spec.md, plan.md, data-model.md, contracts/compare-metrics.md, research.md, quickstart.md
**Tests**: required (constitution V, test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Create `tests/candidate_feedback.cmake` (MG-502..506 Qt-free checks) and include it from `tests/CMakeLists.txt`; register `core.compare_metrics` (PASS_REGULAR_EXPRESSION "compare_metrics_check: OK")
- [X] T002 [P] Register research source S890 (JCGM 100:2008 clauses 7.1.4, 7.2.1) in `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md` and write `docs/round3/research/mg-502-compare-metrics.md`

## Phase 2: Foundational (tests first)

- [X] T003 Declare the contract in `include/midigenesis/orchestration/compare_metrics.h` (request, column, value, row, finding, comparison, `compareCandidateMetrics`; no aggregate score member) with stub definitions in `src/orchestration/compare_metrics.cpp`
- [X] T004 Write `tests/core_standalone/compare_metrics_check.cpp` covering FR-001..FR-009 / SC-001..SC-005 on the session mode fixture (two scripted bass@s01 candidates + base); write `tests/gui/test_compare_metrics_panel.cpp` (FR-010) against a stub panel; build and record the red phase in `.autonomy/evidence/MG-502/red-phase.log`

## Phase 3: User Story 1 - Measured differences side by side (P1)

**Independent test**: values equal an independent `computeSymbolicMetrics`; no score field; no forbidden phrases.

- [X] T005 [US1] Implement loading (1..8 distinct records via `loadCandidate`, base via `snapshotAt` + token check), metric selection ("each must be a registered symbolic metric") and per-column computation in `src/orchestration/compare_metrics.cpp`
- [X] T006 [US1] Implement rows: raw, units, normalized, confidence, explanation, direction, confidence rule, delta vs reference with the lower confidence, `changed`; `text()` with the disclaimer in `src/orchestration/compare_metrics.cpp`

## Phase 4: User Story 2 - Unknowns and target ranges (P1)

**Independent test**: unknown cells have no number and keep the explanation; fits equal `interpretMetric`.

- [X] T007 [US2] Implement unknown handling (no raw/value/delta in JSON or text, "unknown (reason)") and target range + source (style table, else registry neutral range) and fit per value; style resolution order (chosen, reference metadata, none)

## Phase 5: User Story 3 - Localized findings (P2)

**Independent test**: findings equal `localizeMetric` flagged slices of the candidate version.

- [X] T008 [US3] Implement default localize metrics (up to 3 known metrics with the largest absolute difference, ties by id) and at most 5 flagged slices per candidate and metric

## Phase 6: User Story 4 - Provenance (P2)

**Independent test**: fingerprint identical twice and after reopen; changes with the candidate set; refusals write nothing.

- [X] T009 [US4] Implement column provenance, stored-measure agreement (record baseline measures vs recomputed `computeMetrics`, tolerance 1e-9), basesDiffer, metric schema/registry count, canonical `toJson()` and SHA-256 fingerprint
- [X] T010 [US4] Implement the undocked `src/gui/compare_metrics_panel.{h,cpp}` (candidate list, base reference toggle, changed-only filter, metric filter, Compare, table, findings, provenance, status; accessible names)

## Phase 7: Polish

- [X] T011 Add capability-map rows for the panel's object names in `docs/round3/ux/capability-map.md`; run `python -I scripts/ux_capability_check.py` and `python -I scripts/research_check.py`
- [X] T012 Native verification: Release build, `ctest -R "core.compare_metrics|test_compare_metrics_panel"` plus candidate store / proposal detail regressions; Qt-free core Release build and `core.compare_metrics`; logs in `.autonomy/evidence/MG-502/`
- [X] T013 Evidence README in `.autonomy/evidence/MG-502/README.md` (what ran, mocks, not claimed); scoped commit

## Dependencies

T001-T004 before stories; US1 -> US2 -> US3 -> US4 (one source file); T010 after T009; Polish last.

## Parallel opportunities

T002 parallel with T003/T004. Optional real validation: none (no provider, no listening; owner walkthrough of the panel is separate and not claimed).

## Implementation strategy

MVP = US1 + US2 (the honest table); then findings and provenance; panel last.

## Phase 8: Convergence

- [X] T014 Add a style choice (song metadata / no style / each registry style) to `src/gui/compare_metrics_panel.cpp` passing `CompareMetricsRequest::style`, with a panel test, per Clarifications (style chosen by the person) and FR-010 (partial)
