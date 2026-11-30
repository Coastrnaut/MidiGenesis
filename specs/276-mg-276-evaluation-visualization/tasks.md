# Tasks: MG-276 Evaluation visualization

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `CurvePoint`, `TrackBreakdown`, `EvaluationView`, `CandidateDifference` and the functions of contracts/evaluation-api.md in include/midigenesis/analysis/evaluation_view.h (FR-001, FR-003)
- [X] T002 Declare `SimilarityHeatmapModel`, `CurveModel`, `TrackBreakdownModel`, `CandidateDiffModel`, `EvaluationPlot`, `EvaluationPanel` in src/gui/evaluation.h (FR-002)

## Phase 2: User Story 1 - Form and arc (P1)

- [X] T003 [US1] Write failing tests `coreViewAndErrors` (AABA-like 8-bar fixture: 8 x 8 matrix, similarity 1 for bars 0/4 and transposed bars 0/6, < 1 for 0/2; 8 tension and 8 energy points, energy max 1 at the louder bars; empty piece -> 0 bars), `models` (heatmap model counts, Display "1.000", UserRole, BackgroundRole = heatColor, ToolTip, headers; curve model; stale flag after a document change while hidden, recompute on refresh) and `renderedPlot` (heatmap cell-centre pixels equal heatColor(value); energy and tension colours present near computed curve points; empty view white) in tests/gui/test_evaluation.cpp (FR-001, FR-002, SC-001)

## Phase 3: User Story 2 - Per-track breakdown (P1)

- [X] T004 [US2] Extend tests: breakdown model 2 rows x (2 + 8) columns with track names and metric headers; `evaluation.unknown_metric` and `evaluation.unsupported_family` errors in tests/gui/test_evaluation.cpp (FR-004)

## Phase 4: User Story 3 - Candidate differences (P1)

- [X] T005 [US3] Write failing tests `candidateDifferencesSorted` (|delta| descending, unknown last, CSV row format) and the diff model (row count = symbolic metric count, header "B - A", sorted UserRole values) in tests/gui/test_evaluation.cpp (FR-001, FR-002)

## Phase 5: User Story 4 - Export (P2)

- [X] T006 [US4] Write failing test `exportJsonCsv` (JSON parses with schema, 8 x 8 similarity, 8 tension, 2 tracks, candidates.b name, non-empty differences; CSV header, 64 similarity, 8 tension, 8 energy, 16 track_metric, >0 difference rows, 4 fields per line; unwritable path fails with a message) and `studioDockAndAccessibility` (dockEvaluation and evaluationPanel exist; three named buttons; every panel button named or labelled; tables named with named corner buttons; panel recomputes when the dock is shown) in tests/gui/test_evaluation.cpp (FR-003, FR-005, SC-002, SC-003)
- [X] T007 Record the failing build to .autonomy/evidence/MG-276/red-phase-build.log
- [X] T008 Implement src/analysis/evaluation_view.cpp per spec Clarifications
- [X] T009 Implement src/gui/evaluation.cpp (models, plot, panel, lazy refresh, QSaveFile export, accessible names, nameTableCornerButton) and add the `dockEvaluation` dock and `evaluation()` accessor in src/gui/mainwindow.h / src/gui/mainwindow.cpp

## Phase 6: Polish

- [X] T010 [P] Add docs/metrics/evaluation-view.md (proxies, layouts, limitations) and a pointer in docs/metrics/round2-families.md
- [X] T011 Run native gates (Debug, Release, core-only) incl. test_evaluation, test_studio, studio.startup; save logs under .autonomy/evidence/MG-276/ (SC-004)
- [X] T012 Commit `feat(mg-276): ...` without attribution trailers

## Dependencies

T001, T002 -> tests T003..T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012.

## Parallel opportunities

T010 alongside T009.

## Implementation strategy

MVP = US1 heatmap and curves; then breakdown, differences and export.

## Phase 7: Convergence

- [X] T013 Add test `silentBar` (fixture with bar 3 emptied: tension of bar 3 unknown, energy 0, curve model shows "unknown" for tension and 0.000 for energy, plot still renders) in tests/gui/test_evaluation.cpp per US1/AC2 (partial)
