# Tasks: MG-257 Metric baseline audit

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (constitution Â§V, test-first). Tests are written and the failing build is recorded before implementation.

## Phase 1: Setup

- [X] T001 Create directories `tests/support/`, `tests/fixtures/metrics/`, `docs/metrics/` and register `metric_tool` plus CTest `core.metric_baseline` (outside the Qt block, so it runs in the core preset) in tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write deterministic reference fixtures `empty`, `single_note`, `drums_only`, `c_major_song`, `dissonant_cluster`, `syncopated_expressive`, `reference_trance` (progressive_trance, 128 BPM, D minor, seed 2026) in tests/support/metric_reference_fixtures.h (header-only, mg_core only)
- [X] T003 Declare the registry API exactly as in contracts/metric-registry-api.md in include/midigenesis/analysis/metric_registry.h

## Phase 3: User Story 2 - Detect silent changes (P1, freeze first so no code change can precede it)

**Independent test**: snapshot of unchanged code equals the frozen file byte-for-byte; planted rename/value/unknown mutations are reported with fixture and ID.

- [X] T004 [US2] Write failing tests `baselineSnapshotMatchesFrozenFixture`, `snapshotDiffNamesMutations`, `computeAllMetricsMatchesBaseline` in tests/unit/test_metric_registry.cpp
- [X] T005 [US2] Record the failing build to .autonomy/evidence/MG-257/red-phase-build.log
- [X] T006 [US2] Implement `baselineSnapshot` (`%.17g`, LF, header with schema/count) and `diffSnapshots` (CRLF-tolerant, names fixture+id) in src/analysis/metric_registry.cpp
- [X] T007 [US2] Implement `metric_tool` snapshot/freeze/check in tests/tools/metric_tool.cpp; freeze `tests/fixtures/metrics/baseline_v1.txt` from the UNCHANGED baseline code (analysis.cpp untouched)
- [X] T008 [US2] Confirm Debug and Release snapshots are byte-identical (compare tool output of both configurations)

## Phase 4: User Story 1 - Inventory (P1)

**Independent test**: 39 baseline specs in catalog order, every field non-empty, kinds and overlap classes present.

- [X] T009 [US1] Write failing tests `registryBaselineOrderAndFields`, `overlapPartnersExist`, `kindsSeparateDescriptorsFromConformance` in tests/unit/test_metric_registry.cpp
- [X] T010 [US1] Author the 39 baseline `MetricSpec` entries (formula, units, direction, target range within [0,1], scope, confidence, unknownWhen, kind, overlap, fixture) from src/analysis/analysis.cpp in src/analysis/metric_registry.cpp
- [X] T011 [US1] Write the audit narrative (raw descriptors vs conformance scores, redundancy clusters, "not taste" statement) in docs/metrics/baseline-audit.md

## Phase 5: User Story 3 - Count and schema (P2)

**Independent test**: `metricCount()` equals unique IDs; schema version appears in exports.

- [X] T012 [US3] Write failing test `countAndSchemaVersion` in tests/unit/test_metric_registry.cpp
- [X] T013 [US3] Implement `metricCount`, `findMetricSpec`, `registryJson`, `registryMarkdown` in src/analysis/metric_registry.cpp; add `write-docs` and docs staleness to `check` in tests/tools/metric_tool.cpp
- [X] T014 [US3] Hand-write JSON schema docs/metrics/metric-schema-v1.json; generate docs/metrics/metric-catalog.md and docs/metrics/metric-registry.json with `metric_tool write-docs docs/metrics`

## Phase 6: Polish

- [X] T015 Run full gates (windows-msvc debug/release build+ctest; windows-msvc-core configure/build/test) and store logs under .autonomy/evidence/MG-257/
- [X] T016 Commit `feat(mg-257): ...` without attribution trailers

## Dependencies

T001-T003 â†’ US2 (T004-T008) â†’ US1 (T009-T011) â†’ US3 (T012-T014) â†’ T015-T016. US2 comes first so that the freeze happens before any other code is added.

## Parallel opportunities

T002 and T003 [different files]; T011 alongside T010; T014 schema alongside T013.

## Implementation strategy

MVP = US2 (frozen regression guard). Then the inventory, then count/exports.

## Phase 7: Convergence

- [X] T017 Add CTest core.metric_freeze_refuses (metric_tool freeze on the committed baseline must exit non-zero) in tests/CMakeLists.txt per FR-011 (partial)
