# Tasks: Onset-count melody chord-tone ratio metric

**Input**: Design documents from `specs/1248-mg-1248-onset-count-melody-chord-tone-ratio-metric/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: requested by the acceptance (planted pass and planted failure per AC); test tasks come before the code they check.

Group note: MG-1248..MG-1252 share `src/analysis/metric_literature.cpp`, `tests/core_standalone/literature_metrics_check.cpp` and `tests/core_standalone/literature_metrics_mcp_check.cpp`; MG-1248 creates them (its Phase 2), later features add their own blocks.

## Phase 1: Setup

- [x] T001 Record the relation-table sha256 before this feature's rows (`mg_core_tests r6_metric_relation_declarations_check` output or docs/lab/engineering/rounds/round6/metric-relations.md) in specs/1248-mg-1248-onset-count-melody-chord-tone-ratio-metric/evidence/targeted-tests.txt

## Phase 2: Foundational

- [x] T002 Create src/analysis/metric_literature.cpp with the `literature` family helpers (spec builder setting family `literature`, version 1, per-metric source, fixture `tests/core_standalone/literature_metrics_check.cpp`) and the core guard `core::guardMetricFamily("literature")` at the compute entry
- [x] T003 Declare `literatureSpecs()` and `computeLiteratureMetrics(const Composition&)` in src/analysis/metric_literature.h (implementation note: src/analysis/metric_families.h is under the seam-contract freeze, tests/r6/seams/seam_contract_frozen.cmake, so the declarations live in a new internal header)
- [x] T004 Append the family in src/analysis/metric_registry.cpp: buildRegistry (after seam), computeExtendedMetrics (after seam) and computeFamilyMetrics (`literature`)
- [x] T005 Create tests/core_standalone/literature_metrics_check.cpp (mode argument per feature, prints `literature_metrics_check: OK (<mode>)`) and tests/core_standalone/literature_metrics_mcp_check.cpp (metrics.catalog lists every literature id once; evaluate.metrics with family `literature` returns them); register both in tests/core/CMakeLists.txt (`mcp.literature_metrics` links mg_mcp)

## Phase 3: User Story 1 - planted value (Priority: P1)

**Goal**: `harmony.melody_onset_chord_tone_ratio` measured as defined. **Independent Test**: `core.literature_onset_chord_tones` with the 3-of-4 fixture (0.75) and its duration-weighted contrast (0.375), plus the three unknown cases.

- [x] T006 [US1] Add mode `onset_chord_tones` to tests/core_standalone/literature_metrics_check.cpp: the 3-of-4 fixture (0.75) and its duration-weighted contrast (0.375), plus the three unknown cases; values read through `analysis::computeSymbolicMetrics` (the evaluate.metrics engine)
- [x] T007 [US1] Register CTest `core.literature_onset_chord_tones` in tests/core/CMakeLists.txt (`mg_core_tests literature_metrics_check onset_chord_tones`, pass pattern `literature_metrics_check: OK [(]onset_chord_tones[)]`)
- [x] T008 [US1] Add the spec entry or entries for `harmony.melody_onset_chord_tone_ratio` to `literatureSpecs()` in src/analysis/metric_literature.cpp (formula, units, direction, advisory range, scope, confidence, unknown conditions, overlap and source exactly as spec FRs)
- [x] T009 [US1] Implement the computation of `harmony.melody_onset_chord_tone_ratio` in `computeLiteratureMetrics` in src/analysis/metric_literature.cpp per plan.md Algorithm
- [x] T010 [US1] Add relation-declaration rows for `harmony.melody_onset_chord_tone_ratio` to src/analysis/metric_relations_data.cpp using existing reason keys

## Phase 4: User Story 2 - catalog (Priority: P1)

**Goal**: catalog golden and metrics.catalog list the metric with definition and source.

- [x] T011 [US2] Extend tests/core_standalone/literature_metrics_mcp_check.cpp so `metrics.catalog` lists `harmony.melody_onset_chord_tone_ratio` once each with non-empty formula and a source naming the publication
- [x] T012 [US2] Regenerate the catalog golden and metric docs (metric_tool write-docs docs/metrics docs/lab/reference/metrics; relation and validity tables; metric card pages) from the built tools

## Phase 5: Polish

- [x] T013 Build (agent-ninja-release through the build token) and run `core.literature_onset_chord_tones`, `mcp.literature_metrics`, `core.metric_baseline`, `core.r6_metric_relation_declarations`, `core.r6_metric_validity`, `core.r6_metric_cards`; record results and the new relation-table sha256 in specs/1248-mg-1248-onset-count-melody-chord-tone-ratio-metric/evidence/targeted-tests.txt

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish. MG-1249..MG-1252 depend on MG-1248 Phase 2 only.

## Parallel opportunities

Test-mode writing (US1 first task) and spec entries are in different files and can proceed side by side.

## Implementation strategy

MVP = US1 (planted value). US2 then adds the catalog evidence.
