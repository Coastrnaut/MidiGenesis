# Tasks: Versioned voice-pair, closing-tonic and all-lead metrics, and weighted chromaticism (MG-2063)

**Input**: Design documents from `specs/2063-mg-2063-evaluation-metric-catalog-and-calibration-system-mea-22/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/versioned-metrics.md

**Tests**: requested by the spec (four AC tests, identity test).

## Phase 1: Setup

- [ ] T001 Confirm the identity baseline tests/analysis/expected/metrics_identity_w1.tsv is recorded at the base revision

## Phase 2: Foundational

- [ ] T002 Declare `versionedSpecs()` and `computeVersionedMetrics(const Composition&)` in src/analysis/metric_research.h; dispatch family `versioned` after `coordination` in src/analysis/metric_registry.cpp
- [ ] T003 Add relation rows for the twelve ids, copied from the old ids' rows (cells that cite MG-287's tests of the old id, mg287_tempo and mg287_vel, become their untested equivalents tick and vel0), in src/analysis/metric_relations_data.cpp

## Phase 3: User Story 1 - Voice pairs follow the parts (P1)

- [ ] T004 [US1] Implement `voice.parallel_perfect_rate_v2` (each part's highest sounding pitch at each distinct pitched onset; pairs of parts sounding and both moving; parallel when same direction and interval mod 12 in {0, 7}; unknown when no pair counted) in src/analysis/metric_versioned.cpp
- [ ] T005 [US1] Add case `voice_pairs_tracks` (A 60 -> 69, B 67 -> 62: old id 1, v2 0) to tests/analysis/research_metrics_check.cpp; register `analysis.voice_pairs_tracks` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - Closing on the section's own tonic (P1)

- [ ] T006 [US2] Implement `harmony.cadence_strength_v2` and `longform.final_resolution_v2` with the key in force at the bar (latest key change at or before it, else the song key) in src/analysis/metric_versioned.cpp
- [ ] T007 [US2] Add case `closing_tonic_section` (C major with a change to A minor for the last section ending on A minor) and register `analysis.closing_tonic_section`

## Phase 5: User Story 3 - Every lead track is scored (P1)

- [ ] T008 [US3] Implement the eight `melody.*_v2` ids (each lead "pitched, role Lead, at least five notes" scored alone on a one-lead copy through the baseline metrics; interval-count weighted mean over leads where known; fewer than two leads -> old value with explanation prefix "single lead:") in src/analysis/metric_versioned.cpp
- [ ] T009 [US3] Add case `all_lead_tracks` (stepwise lead and leaping lead: v2 between the two per-lead values; one lead: v2 == old) and register `analysis.all_lead_tracks`

## Phase 6: User Story 4 - Weighted chromaticism (P2)

- [ ] T010 [US4] Implement `harmony.chromaticism_weighted` (song-key scale as `harmony.chromaticism`; pitched note time; raw = sum min(1, 12 x T_pc / T); normalized raw / 5 clamped; unknown with no pitched notes) in src/analysis/metric_versioned.cpp
- [ ] T011 [US4] Add case `chromaticism_weighted` (same count, short vs long out-of-scale note: old ids equal, weighted differs) and register `analysis.chromaticism_weighted`

## Phase 7: User Story 5 - Nothing already measured moves (P1)

- [ ] T012 [US5] Run `core.metrics_identity_w1`, `cli.chart_bytes_mg3527`, `core.r6_metric_relation_declarations` and the catalogue validity test; 0 changed old rows

## Phase 8: Polish

- [ ] T013 Update the metric count in README.md and docs/guides/engines.md with the other new ids

## Dependencies

T001 first; T002-T003 before stories; stories independent; T012-T013 last.

## Parallel Example

The four metric groups are independent functions in one file; their test cases share one test file.

## Implementation Strategy

MVP = US1-US3 + US5 (the three bug fixes under new ids); US4 is additive.
