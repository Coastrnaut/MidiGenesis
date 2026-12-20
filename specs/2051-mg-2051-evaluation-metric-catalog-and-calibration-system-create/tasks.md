# Tasks: Coordination, overlap, late-song surprise and hierarchy depth descriptors (MG-2051)

**Input**: Design documents from `specs/2051-mg-2051-evaluation-metric-catalog-and-calibration-system-create/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/coordination-metrics.md

**Tests**: requested by the spec (planted known answers per id, identity test).

## Phase 1: Setup

- [ ] T001 Confirm the shared identity baseline tests/analysis/expected/metrics_identity_w1.tsv is recorded at the base revision (MG-1485 T002)

## Phase 2: Foundational

- [ ] T002 Declare `coordinationSpecs()` and `computeCoordinationMetrics(const Composition&)` in src/analysis/metric_research.h and dispatch family `coordination` after `relative_register` in src/analysis/metric_registry.cpp
- [ ] T003 Add the four relation rows and reasons `b_shiftref`, `ppm_doubt_t`, `hier_doubt_t`, `b_quarter` in src/analysis/metric_relations_data.cpp (surprise and depth cells undeclared with doubt reasons)

## Phase 3: User Story 1 - Onset alignment beyond chance (P1)

- [ ] T004 [US1] Implement `texture.onset_alignment_excess` (w = PPQ/8; whole-bar circular shifts k = 1..n-1; A pitched, B any other part; both "at least 8 onsets"; raw mean excess, normalized (raw + 1) / 2; unknown "song < 2 bars; no pair with >= 8 onsets each"; more than 16 parts or 4096 bars: unknown "too large for the shift reference") in src/analysis/metric_coordination.cpp
- [ ] T005 [US1] Add case `onset_alignment` (identical parts excess > 0, offbeat parts |excess| < 0.05, short parts unknown) to tests/analysis/research_metrics_check.cpp; register `core.coordination_onset_alignment` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - Pitch-range overlap (P1)

- [ ] T006 [US2] Implement `texture.pitch_range_overlap` (joint span 0 -> 1; unordered pitched pairs; drums excluded; unknown "fewer than two pitched parts with notes") in src/analysis/metric_coordination.cpp
- [ ] T007 [US2] Add case `range_overlap` (0, 1/3, 1, unknown) and register `core.coordination_range_overlap`

## Phase 5: User Story 3 - Late-song surprise (P2, doubt)

- [ ] T008 [US3] Implement `melody.late_song_surprise` (PPM orders 0..3, interpolated method C, order -1 uniform 1/128, online same-song; early bars < ceil(n/4), late bars >= n - ceil(n/4); raw late IC bits, normalized min(1, raw / 7); unknown "fewer than 32 lead notes; no event in either quarter"; card says doubt) in src/analysis/metric_coordination.cpp
- [ ] T009 [US3] Add case `late_surprise` (repeated figure late < early; new pitches late > early; 20 notes unknown) and register `core.coordination_late_surprise`

## Phase 6: User Story 4 - Hierarchy depth (P2, doubt)

- [ ] T010 [US4] Implement `form.hierarchy_depth` (sizes {1,2,4,8,16}; full blocks from bar 0; non-adjacent i < j - 1; Jaccard of (offset, pitch) >= 0.9, both non-empty; raw 0..5, normalized raw / 5; unknown "fewer than 8 bars"; card says doubt) in src/analysis/metric_coordination.cpp
- [ ] T011 [US4] Add case `hierarchy_depth` (AABA >= 1; no repeat 0; 6 bars unknown) and register `core.coordination_hierarchy_depth`

## Phase 7: User Story 5 - Nothing already measured moves (P1)

- [ ] T012 [US5] Run `core.metrics_identity_w1`, `cli.chart_bytes_mg3527`, `core.r6_metric_relation_declarations` and the catalogue validity test; all pass with 0 changed old rows

## Phase 8: Polish

- [ ] T013 Update the documented metric count in README.md and docs/guides/engines.md together with the other new ids of this branch

## Dependencies

T001 before src/ edits; T002-T003 before T004..T011; US1..US4 independent of each other; T012-T013 last.

## Parallel Example

T005/T007/T009/T011 are cases in one test file, so they are sequential; the four metric functions are independent.

## Implementation Strategy

MVP = US1 + US2 + US5; US3 and US4 add the two doubt descriptors.
