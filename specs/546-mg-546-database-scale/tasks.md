# Tasks: MG-546 Database scale

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/scale-report.md](contracts/scale-report.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register sources S758 (SQLite EXPLAIN QUERY PLAN) and S759 (SQLite query optimizer overview) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; notes in docs/round3/research/database-scale.md

## Phase 2: Foundational (tests first)

- [X] T002 Write scripts/workspace_scale_check.py per contracts/scale-report.md (sizes, counts formula, plans "indexed", pruning identical, versions_verified == revisions, wal_after_truncate_bytes == 0, memory_ratio_ok == (memory_ratio <= 1.25)) with --selftest; fixtures tests/fixtures/perf/workspace_scale_valid.json and negatives workspace_scale_scan.json, workspace_scale_pruned.json, workspace_scale_wal.json, workspace_scale_ratio.json
- [X] T003 tests/tools/workspace_scale_bench.cpp (build, lookups, WAL samples, pruning check, peak memory per child, EXPLAIN of the store's growing-table statements); register perf.workspace_scale_checker, perf.workspace_scale_smoke and perf.workspace_scale_record in tests/performance.cmake
- [X] T004 Red phase: run the smoke on schema 6 and record which statements scan or sort (.autonomy/evidence/MG-546/red-phase.log)

## Phase 3: User Story 2 - every lookup uses an index (P1)

- [X] T005 [US2] Add src/workspace/schema/0007_history_indexes.sql with the indexes the red phase requires; kSchemaVersion 7 in include/midigenesis/workspace/schema.h; update pinned schema tests (tests/core_standalone/workspace_schema_check.cpp static_assert, tests/scripts/test_workspace_schema.py user_version) deliberately
- [X] T006 [US2] Upgrade test: a schema-6 workspace (built before the migration in the bench smoke or a workspace_qt test) opens at 7 with identical row counts

## Phase 4: User Story 1 - large histories (P1)

- [X] T007 [US1] Native run sizes 1,000 and 5,000 (Release): .autonomy/evidence/MG-546/scale.json + log; lookups, WAL samples, plans

## Phase 5: User Story 3 - memory and pruning (P1)

- [X] T008 [US3] Report memory ratio and pruning check in the native run; summarize in docs/round3/research/database-scale.md

## Phase 6: Polish

- [X] T009 Release build -j 16, targeted ctest (perf.workspace_scale*, workspace, schema, recovery tests), Qt-free core build + core ctest (schema check); .autonomy/evidence/MG-546/verification.log

## Dependencies

T002-T004 before T005; T005 before T006-T008. MVP: US2 (indexes) with US1 measurements.

## Phase 7: Convergence

- [X] T010 Record in docs/round3/research/database-scale.md that the plan check named perf.workspace_scale_plans in plan.md runs inside perf.workspace_scale_smoke (a fresh workspace, every statement indexed) and perf.workspace_scale_record, so no separate test exists, per plan: Testing (partial)
