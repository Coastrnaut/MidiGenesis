# Tasks: MG-264 Cross-track groove descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `computeGrooveDescriptors(c, RhythmSettings)` in include/midigenesis/analysis/metric_registry.h
- [X] T002 Extend `metric_tool dump` with track `channel` and `tempos` (additive) in tests/tools/metric_tool.cpp

## Phase 2: Foundational

- [X] T003 Declare `grooveSpecs()`, `computeGrooveMetrics(c, settings)` and the shared sixteenth-grid helper in src/analysis/metric_families.h; export the helper from src/analysis/metric_rhythm.cpp without changing MG-263 behaviour

## Phase 3: User Story 1 - Rhythm section lock (P1)

**Independent test**: kick-bass 0.75; coverage 5/12; collisions 1/9; timing 10.4167 ms (120 BPM) and 20.8333 ms (60 BPM).

- [X] T004 [US1] Write failing tests `registered`, `kickBassAlignment`, `coverageAndCollisions`, `timingDeviationMilliseconds` in tests/unit/test_metric_groove.cpp
- [X] T005 [P] [US1] Add the groove section (own tolerance matching, own grid, own tick-to-ms) to tests/oracles/metric_family_oracle.py
- [X] T006 [US1] Record the failing build to .autonomy/evidence/MG-264/red-phase-build.log
- [X] T007 [US1] Implement parts, kick/bass detection ("pitch 35 or 36" on drum tracks), alignment (tol = ppq / 8 inclusive), coverage, collision density and timing deviation in src/analysis/metric_groove.cpp; append family in src/analysis/metric_registry.cpp

## Phase 4: User Story 2 - Accent agreement (P1)

- [X] T008 [US2] Write failing test `accentAgreement` (1.0 for proportional profiles; (1 - 2 x 0.9622504)/3 with an inverse third part) in tests/unit/test_metric_groove.cpp
- [X] T009 [US2] Implement per-part (meter, slot) profiles and mean pairwise Pearson (>= 3 shared keys, variance both sides) in src/analysis/metric_groove.cpp

## Phase 5: User Story 3 - Genre-conditioned targets (P2)

- [X] T010 [US3] Write failing test `genreConditionedTargets` (all 4 genres x 5 metrics present; 9 ms timing above for house, within for hiphop; every metric interpreted differently by at least two genres for some value) in tests/unit/test_metric_groove.cpp
- [X] T011 [US3] Add genre rows to src/analysis/metric_style.cpp

## Phase 6: User Story 4 - Unknowns (P2)

- [X] T012 [US4] Write failing test `unknownHandling` (empty, single part, no kick, no bass, busiest part fills all slots) in tests/unit/test_metric_groove.cpp
- [X] T013 [US4] Ensure unknown rules per data-model.md in src/analysis/metric_groove.cpp

## Phase 7: Polish

- [X] T014 Regenerate docs/metrics/metric-catalog.md and metric-registry.json; add the groove section and genre table to docs/metrics/round2-families.md
- [X] T015 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families
- [X] T016 Commit `feat(mg-264): ...` without attribution trailers

## Dependencies

T001-T003 → US1 → US2 → US3 → US4 → polish; test tasks T004/T008/T010/T012 written before T006.

## Parallel opportunities

T005 alongside T004.

## Implementation strategy

MVP = US1 synthetic multitrack lock descriptors; then accent agreement; then genre targets; then unknown hardening.

## Phase 8: Convergence

- [X] T017 Add test `declaredSwingOnGrid` (drums at 0/240, bass at 0/320: collisions 1/3 undeclared, 1.0 with swing 2/3 via settings and metadata) in tests/unit/test_metric_groove.cpp per spec Edge Cases (partial)
