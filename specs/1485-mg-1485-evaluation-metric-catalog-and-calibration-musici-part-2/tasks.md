# Tasks: Key-relative octave-band register metrics (MG-1485)

**Input**: Design documents from `specs/1485-mg-1485-evaluation-metric-catalog-and-calibration-musici-part-2/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/relative-register-metrics.md

**Tests**: requested by the spec (planted known answers, metamorphic test, identity test).

## Phase 1: Setup

- [ ] T001 Register `core.metrics_identity_w1` (mg_core_tests `metrics_identity_w1_check check`) in tests/analysis/CMakeLists.txt with the program tests/analysis/metrics_identity_w1_check.cpp
- [ ] T002 Record the base-revision expected rows (before any src/ change) into tests/analysis/expected/metrics_identity_w1.tsv with `metrics_identity_w1_check record`

## Phase 2: Foundational

- [ ] T003 Create the internal header src/analysis/metric_research.h declaring the research families (relative_register, coordination, versioned) and their compute functions
- [ ] T004 Hook the families into src/analysis/metric_registry.cpp after `literature` (specs appended in buildRegistry; dispatch in computeFamilyMetrics/computeExtendedMetrics)

## Phase 3: User Story 1 - Register change that does not depend on the key (P1)

**Independent test**: `core.relative_register_known`

- [ ] T005 [US1] Implement `pitch.relative_register_shift_jsd` and `texture.relative_register_occupancy` (bands relative to the song-wide reference pitch L, clamp of out-of-range bands, drums excluded, unknown rules per data-model.md; cards state drum lanes are excluded and the invariance scope "within range, pitched lanes") in src/analysis/metric_relative_register.cpp
- [ ] T006 [US1] Add the planted known-answer case `relative_register_known` to tests/analysis/research_metrics_check.cpp and register `core.relative_register_known` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - The invariance is proven (P1)

**Independent test**: `core.relative_register_metamorphic`

- [ ] T007 [US2] Add reason `relband_t` and the two relation rows (transpose cell cites `core.relative_register_metamorphic`, scope "within range, pitched lanes") in src/analysis/metric_relations_data.cpp
- [ ] T008 [US2] Add case `relative_register_metamorphic` (transposes +1, +7, +12, -12, -5 over at least three planted songs and the four gate-matching Funk chart fixtures of MG-3716, 35 or more cases; values byte-equal; one clipping case reported not invariant) to tests/analysis/research_metrics_check.cpp and register `core.relative_register_metamorphic`

## Phase 5: User Story 3 - Nothing already measured moves (P1)

**Independent test**: `core.metrics_identity_w1`, `cli.chart_bytes_mg3527`

- [ ] T009 [US3] Run `core.metrics_identity_w1` and `cli.chart_bytes_mg3527` after the change; both pass with 0 changed old rows
- [ ] T010 [US3] Run the catalogue and relation guards (`core.r6_metric_relation_declarations`, `mcp.r6_metrics_catalog_validity`, metric count tests) and update the documented metric counts in README.md and docs/guides/engines.md

## Phase 6: Polish

- [ ] T011 Leave captures untouched unless a guard requires a new versioned capture (ruling 253); record the outcome in the final report

## Dependencies

T001-T002 before any src/ edit; T003-T004 before T005; T005 before T006-T008; T009-T010 last. US1 and US2 share the
new file; US3 checks the whole branch.

## Parallel Example

T006 and T007 touch different files and can run together once T005 is done.

## Implementation Strategy

MVP = US1 + US3 (ids registered, nothing moves); US2 adds the metamorphic proof the relation cells cite.
