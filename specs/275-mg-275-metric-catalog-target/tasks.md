# Tasks: MG-275 Metric catalog target

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Add trailing `std::string source;` to `MetricSpec` in include/midigenesis/analysis/metric_registry.h and declare `MetricCatalogSummary`, `kMetricCatalogTarget`, `metricCatalogSummary`, `summarizeCatalog` in include/midigenesis/analysis/metric_catalog.h (FR-001, FR-003)

## Phase 2: Foundational

- [X] T002 Add `metric_tool catalog-check <root>` (summary line per contracts/catalog-api.md; scans every file under tests/ except tests/fixtures/ for each id; exit 1 on shortfall, field gaps or untested ids) in tests/tools/metric_tool.cpp and CTest `core.metric_catalog_target` in tests/CMakeLists.txt outside the Qt block (FR-002, FR-005)

## Phase 3: User Story 1 - Verified catalog target (P1)

- [X] T003 [US1] Write failing tests `uniqueAndDistinctCounts` (registered 110, unique 110, distinct 106, 4 merged groups with the expected pairs, perKind sums to unique, meetsTarget), `shortfallDetected` (summarizeCatalog on the registry minus 7 independent metrics -> distinct 99 < 100 -> meetsTarget false), `duplicateIdCountedOnce` (spec list with one id twice -> unique = registered - 1, incomplete names "duplicate id"), `transitiveMerge` (a~b, b~c high-overlap -> one group of 3) in tests/unit/test_metric_catalog.cpp (FR-001, FR-002, SC-001)

## Phase 4: User Story 2 - Complete documentation (P1)

- [X] T004 [US2] Write failing tests `everyFieldPresent` (0 incomplete; every source non-empty and contains "S0" or "original"; no direction contains "better"), `fieldGapsReported` (blank formula / blank source / direction "better" / target 0.8..0.2 / unknown overlap partner each reported by id and field), `exportsCarrySource` (registryJson has "source" per metric and "distinct_after_dedup"; registryMarkdown has a source column, "Catalog target" and "not claims of quality") in tests/unit/test_metric_catalog.cpp (FR-003, FR-004, FR-007, SC-002)

## Phase 5: User Story 3 - Test coverage (P1)

- [X] T005 [US3] Write failing test `everyMetricKnownOnSomeFixture` (symbolic: computeSymbolicMetrics over metricReferenceFixtures + syntheticCalibrationSet; audio: computeAudioPreviewDescriptors over metricReferenceFixtures; every registered id known at least once) in tests/unit/test_metric_catalog.cpp (FR-005, SC-003)
- [X] T006 Record the failing build to .autonomy/evidence/MG-275/red-phase-build.log
- [X] T007 Implement src/analysis/metric_catalog.cpp (union-find over "high-overlap:" partners, field audit per data-model.md) and the per-family source table plus JSON/markdown export changes in src/analysis/metric_registry.cpp (metric ids, order, formulas and values unchanged)
- [X] T008 Regenerate docs/metrics/metric-catalog.md and docs/metrics/metric-registry.json with `metric_tool write-docs docs/metrics`; add the optional `source` and `distinct_after_dedup` properties to docs/metrics/metric-schema-v1.json

## Phase 6: Polish

- [X] T009 [P] Add a "Catalog target (MG-275)" section to docs/metrics/round2-families.md (counts, dedup rule, enforcement, estimates-not-quality)
- [X] T010 Run native gates (Debug, Release, core-only) incl. core.metric_catalog_target, core.metric_baseline, governance.protocol; save logs under .autonomy/evidence/MG-275/ (SC-004)
- [X] T011 Commit `feat(mg-275): ...` without attribution trailers

## Dependencies

T001 -> T002 -> T003..T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel opportunities

T009 alongside T008.

## Implementation strategy

MVP = US1 count enforcement; then field audit and exports; then coverage.

## Phase 7: Convergence

- [X] T012 Document the frozen-baseline-only reporting (summary suffix and `frozen-baseline-only:` lines; baseline ids named only by tests/fixtures/metrics/baseline_v1.txt count as named) in specs/275-mg-275-metric-catalog-target/contracts/catalog-api.md per plan: contracts (partial)
- [X] T013 Add analytic test `baselineOnlyMetricsAnalytic` (arrangement.instrumentation_coverage = 2/3 with a silent declared track; rhythm.density_consistency = 1 for equal onsets per bar) in tests/unit/test_metric_catalog.cpp per US3/AC2 (partial)
