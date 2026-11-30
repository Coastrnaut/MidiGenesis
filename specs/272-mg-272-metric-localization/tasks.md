# Tasks: MG-272 Metric localization

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `SliceKind`, `MetricSlice`, `LocalizationOptions`, `FlaggedSlice`, `MetricLocalization`, `localizeMetric` in include/midigenesis/analysis/localization.h (FR-001, FR-002)

## Phase 2: Foundational

- [X] T002 Declare `detail::computeFamilyMetrics(c, family)` in src/analysis/metric_families.h and implement the dispatcher in src/analysis/metric_registry.cpp calling the same family functions and settings as `computeExtendedMetrics` (audio not dispatched); existing functions unchanged (FR-006)
- [X] T003 Add `metric_tool localize <fixture> <metric>` printing the JSON of contracts/localization-api.md in tests/tools/metric_tool.cpp (FR-005)

## Phase 3: User Story 1 - Planted defect (P1)

**Independent test**: research.md fixture: bar 5 first flagged for `harmony.dissonance_rate` with all cluster note ids; Keys track flagged; composition JSON and all song-level values unchanged; global equals `computeAllMetrics`.

- [X] T004 [US1] Write failing tests `plantedDefectBar`, `plantedDefectTrack`, `noGlobalMutation` (toJson identical, computeAllMetrics identical before/after, global value equal), `phraseSlices` (three melody phrases -> three phrase slices with their notes), `familyDispatchMatchesRegistry` (every symbolic id: slice-free localization global equals computeAllMetrics) in tests/unit/test_localization.cpp (FR-001, FR-003, SC-001, SC-002)
- [X] T005 [P] [US1] Add the localization section to tests/oracles/metric_family_oracle.py: bar and track slices of `pitch.range_semitones`, `pitch.unique_count` and `pitch.class_entropy_weighted` on c_major_song recomputed with the oracle's pitch family on sliced dumps, compared with `metric_tool localize` (FR-005)

## Phase 4: User Story 2 - Suggestions and confidence (P1)

- [X] T006 [US2] Write failing tests `suggestionText` (slice label, metric id, values, direction text, note ids, "Advisory only; nothing was changed."), `flaggedConfidence` (slice confidence x min(1, |dev| / 0.3)), `uniformPieceNotFlagged`, `unknownSlicesExcluded` in tests/unit/test_localization.cpp (FR-002)

## Phase 5: User Story 3 - Errors (P2)

- [X] T007 [US3] Write failing tests `unknownMetric` ("localization.unknown_metric"), `audioRefused` ("localization.unsupported_family"), `badOptions` ("localization.bad_options" for threshold <= 0 and empty kinds), `emptyComposition` (no slices, global unknown) in tests/unit/test_localization.cpp (FR-004)
- [X] T008 Record the failing build to .autonomy/evidence/MG-272/red-phase-build.log
- [X] T009 Implement src/analysis/localization.cpp per spec Clarifications (slice copies, values via computeMetrics / computeFamilyMetrics, median per kind with >= 2 known slices, threshold 0.15, ranking by |deviation| then kind then index, confidence, suggestion template, note ids in track then onset order, error codes)

## Phase 6: Polish

- [X] T010 Add the localization section to docs/metrics/round2-families.md
- [X] T011 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families and all test_metric_* suites; save logs under .autonomy/evidence/MG-272/ (FR-005, FR-006, SC-003)
- [X] T012 Commit `feat(mg-272): ...` without attribution trailers

## Dependencies

T001 -> T002 -> T003 -> tests T004/T006/T007 -> T008 red build -> T009 -> polish.

## Parallel opportunities

T005 alongside T004.

## Implementation strategy

MVP = US1 planted-defect localization; then suggestions/confidence; then error paths.

## Phase 7: Convergence

- [X] T013 Add test `emptyBarsAndTieBreak` (notes only in bars 0 and 3: four bar slices, bars 1-2 with no notes are unknown with empty note ids and never flagged; two slices with equal |deviation| are ranked bar before track, then by index) in tests/unit/test_localization.cpp per spec Clarifications (partial)
