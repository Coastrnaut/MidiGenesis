# Tasks: Structureness indicator metric

**Input**: Design documents from `specs/1250-mg-1250-structureness-indicator-metric/` (spec, plan, research, data-model, contracts, quickstart)

**Tests**: requested by the acceptance (planted pass and planted failure per AC); test tasks come before the code they check.

Group note: MG-1248..MG-1252 share `src/analysis/metric_literature.cpp`, `tests/core_standalone/literature_metrics_check.cpp` and `tests/core_standalone/literature_metrics_mcp_check.cpp`; MG-1248 creates them (its Phase 2), later features add their own blocks.

## Phase 1: Setup

- [x] T001 Record the relation-table sha256 before this feature's rows (`mg_core_tests r6_metric_relation_declarations_check` output or docs/lab/engineering/rounds/round6/metric-relations.md) in specs/1250-mg-1250-structureness-indicator-metric/evidence/targeted-tests.txt

## Phase 2: Foundational

- [x] T002 Depends on MG-1248 Phase 2 (family file, registry hooks, test programs); no new scaffold

## Phase 3: User Story 1 - planted value (Priority: P1)

**Goal**: `form.structureness_short, form.structureness_mid, form.structureness_long` measured as defined. **Independent Test**: `core.literature_structureness` with AABA (SI-short 2/3), shuffled bars (3/8), the contrast with form.repeated_block_coverage, and the too-short song (all unknown).

- [x] T003 [US1] Add mode `structureness` to tests/core_standalone/literature_metrics_check.cpp: AABA (SI-short 2/3), shuffled bars (3/8), the contrast with form.repeated_block_coverage, and the too-short song (all unknown); values read through `analysis::computeSymbolicMetrics` (the evaluate.metrics engine)
- [x] T004 [US1] Register CTest `core.literature_structureness` in tests/core/CMakeLists.txt (`mg_core_tests literature_metrics_check structureness`, pass pattern `literature_metrics_check: OK [(]structureness[)]`)
- [x] T005 [US1] Add the spec entry or entries for `form.structureness_short, form.structureness_mid, form.structureness_long` to `literatureSpecs()` in src/analysis/metric_literature.cpp (formula, units, direction, advisory range, scope, confidence, unknown conditions, overlap and source exactly as spec FRs)
- [x] T006 [US1] Implement the computation of `form.structureness_short, form.structureness_mid, form.structureness_long` in `computeLiteratureMetrics` in src/analysis/metric_literature.cpp per plan.md Algorithm
- [x] T007 [US1] Add relation-declaration rows for `form.structureness_short, form.structureness_mid, form.structureness_long` to src/analysis/metric_relations_data.cpp using existing reason keys

## Phase 4: User Story 2 - catalog (Priority: P1)

**Goal**: catalog golden and metrics.catalog list the metric with definition and source.

- [x] T008 [US2] Extend tests/core_standalone/literature_metrics_mcp_check.cpp so `metrics.catalog` lists `form.structureness_short, form.structureness_mid, form.structureness_long` once each with non-empty formula and a source naming the publication
- [x] T009 [US2] Regenerate the catalog golden and metric docs (metric_tool write-docs docs/metrics docs/lab/reference/metrics; relation and validity tables; metric card pages) from the built tools

## Phase 5: Polish

- [x] T010 Build (agent-ninja-release through the build token) and run `core.literature_structureness`, `mcp.literature_metrics`, `core.metric_baseline`, `core.r6_metric_relation_declarations`, `core.r6_metric_validity`, `core.r6_metric_cards`; record results and the new relation-table sha256 in specs/1250-mg-1250-structureness-indicator-metric/evidence/targeted-tests.txt

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish. MG-1249..MG-1252 depend on MG-1248 Phase 2 only.

## Parallel opportunities

Test-mode writing (US1 first task) and spec entries are in different files and can proceed side by side.

## Implementation strategy

MVP = US1 (planted value). US2 then adds the catalog evidence.
