# Tasks: MG-319 Workspace schema

**Input**: specs/319-mg-319-workspace-schema/ (plan, spec, data-model, contracts/schema.md)
**Tests**: required, written first.

## Phase 1: Setup

- [X] T001 Add `src/workspace/schema/*.sql -text` to .gitattributes so the pinned hash survives checkout

## Phase 2: Foundational (tests first)

- [X] T002 Write the oracle tests/scripts/test_workspace_schema.py (DDL executes with foreign keys on, 17 tables, STRICT, user_version 1, application_id 1296520011, every FK indexed and RESTRICT, seed valid, >= 12 negative fixtures fail, migration fixtures, pinned hash present in schema.cpp)
- [X] T003 [P] Write fixtures tests/fixtures/workspace/schema/v1_seed.sql (every table) and v1_negative.sql (orphans, missing blob, plan-state mismatch, duplicate sequence, wrong id prefix, unknown status, oversize text, blob size/hash/kind, STRICT type, RESTRICT deletes, self parent/dependency, unknown usage numbers, second workspace row, dangling head)
- [X] T004 [P] Write tests/core_standalone/workspace_schema_check.cpp (shipped DDL validates; negative DDL: missing table, not STRICT, FK target undeclared or non-key, FK without index, unbounded column, connection pragmas; comment robustness; planning 0/1/2/-1; pin; LF only)
- [X] T005 Register CTest `core.workspace_schema_standalone` and `governance.workspace_schema_oracle` in tests/CMakeLists.txt; red phase log .autonomy/evidence/MG-319/red-phase.log

## Phase 3: User Story 1 - integrity (P1)

- [X] T006 [US1] Write src/workspace/schema/0001_initial.sql: 17 STRICT tables, typed id CHECKs (40 chars + prefix), 64-hex hashes, 24-char timestamps, ON DELETE RESTRICT, deferrable branch/revision cycle, FK indexes, PRAGMA application_id 1296520011 and user_version 1 only

## Phase 4: User Story 2 - bounds (P1)

- [X] T007 [US2] Bound every TEXT/BLOB column (blobs: `length(data) = size`, `size BETWEEN 0 AND 67108864`; closed enums for kinds/statuses; usage_known rule) in 0001_initial.sql
- [X] T008 [US2] Implement parseSchema/validateSchema/requiredTables in include/midigenesis/workspace/schema.h and src/workspace/schema.cpp

## Phase 5: User Story 3 - migrations (P2)

- [X] T009 [US3] Add cmake/MidiGenesisWorkspaceSchema.cmake (LF-normalised byte-array embedding, configure dependency) and wire the generated source into mg_core in src/CMakeLists.txt
- [X] T010 [US3] Implement migrations()/planMigrations with the pinned SHA-256 literal (`ws.schema.newer|version|pin`) in src/workspace/schema.cpp

## Phase 6: Polish

- [X] T011 Contract specs/319-mg-319-workspace-schema/contracts/schema.md; research note rows already cover S360-S362, S369, S377
- [X] T012 Build Release (Debug skipped per lead speed rule 2026-11-30), targeted ctest, core-only configure/build/ctest; logs to .autonomy/evidence/MG-319/
- [X] T013 Commit MG-319 scoped

## Dependencies

T001 -> T002..T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013. T003/T004 parallel.
