# Tasks: MG-352 Migration safety

**Input**: Design documents from `specs/352-mg-352-migration-safety/` (spec, plan, research, data-model, contracts).
**Tests**: test-first (constitution V): red-phase log under `.autonomy/evidence/MG-352/` before implementation.

## Phase 1: Setup

- [ ] T001 Merge main until MG-347 (`sha256File`, backup helpers) is present; record the base commit in `.autonomy/evidence/MG-352/source-revision.txt`

## Phase 2: Foundational (tests first)

- [ ] T002 [P] Write the Qt-free check `tests/core_standalone/workspace_migration_safety_check.cpp`: `classifySchema` table (fresh, current, upgrade, newer, invalid version `ws.schema.version`), manifest round trip with canonical bytes, refusals (`"schema"` other than `"mg.migration-backup/1"`, `fromVersion` not in "1..toVersion-1", `fileSha256` not 64 lowercase hex, `fileBytes` 0, manifest larger than 64 KiB), folder name format `pre-v<from>-to-v<to>-<yyyymmddThhmmssmmmZ>-<8 hex>`, `verifyMigrationBackupFolder` refusals (missing file, extra file, size mismatch, hash mismatch)
- [ ] T003 [P] Write `tests/workspace_qt/test_workspace_migration.cpp` with fixtures built from the embedded migrations (v5 and v1 files with rows in `workspace`, `blobs`, `events`) and the functions listed in phases 3-5
- [ ] T004 [P] Write the child `tests/tools/workspace_migration_child.cpp` (opens a given file writable with a migration hook that prints `READY` at a given statement index and blocks)
- [ ] T005 Register the three targets in `tests/workspace_saving.cmake` (Qt test and child only when `mg_workspace_qt` exists; Qt test `RUN_SERIAL`), add declarations-only header stubs, build, and save the failing run as `.autonomy/evidence/MG-352/red-phase.log`

## Phase 3: User Story 1 - verified safety copy before upgrade (P1)

**Independent test**: `upgradePublishesVerifiedCopy`, `multiStepUpgradeOneCopy`, `currentAndFreshWriteNoCopy`, `unusableRootRefusesUnchanged`.

- [ ] T006 [US1] Implement `include/midigenesis/workspace/migration_safety.h` and `src/workspace/migration_safety.cpp` (contract; add the source to the mg_core list in `src/CMakeLists.txt`)
- [ ] T007 [US1] Add `migrationBackupRoot`, `migrationHookForTest` and `migrationBackup()` to `include/midigenesis/workspace_qt/sqlite_store.h`
- [ ] T008 [US1] In `src/workspace_qt/sqlite_store.cpp`, classify the file before any pragma; for a writable upgrade write the copy (VACUUM INTO staging, second read-only connection: integrity_check, foreign_key_check, user_version = starting version, application_id; hash; manifest; `verifyMigrationBackupFolder`; rename), removing staging and refusing with `ws.migration.backup` on any failure

## Phase 4: User Story 2 - failed or interrupted upgrade (P1)

**Independent test**: `failureAtEveryStatementKeepsOriginal`, `processKillInsideMigrationKeepsOriginal`.

- [ ] T009 [US2] Call `migrationHookForTest(version, index)` before each migration statement in `migrate()`; an error rolls back and is returned
- [ ] T010 [US2] Verify through an independent raw connection after each failure: user_version 5, integrity ok, fixture rows equal, copy folder verifies; then a normal open upgrades

## Phase 5: User Story 3/4 - newer schema and original formats (P2/P3)

**Independent test**: `newerSchemaRefusedUnchanged`, `readOnlyUpgradeRefusedNoCopy`, `copyKeepsOldLayout`.

- [ ] T011 [US3] Ensure `ws.schema.newer` is raised before any pragma in both modes (file SHA-256 equal before and after)
- [ ] T012 [US4] Assert the copy keeps the old `user_version` and the old `schema_migrations` rows; legacy `.mgproj` imports are already read-only (existing `test_ws_import` coverage, unchanged)

## Phase 6: Polish

- [ ] T013 [P] Research note `docs/round3/research/migration-safety.md`; new source S770 (reused S700, S459) in `docs/research/sources.json`, `docs/research/source-register.md` and the research-review inventory; run `python -I scripts/research_check.py`
- [ ] T014 Release build, targeted ctest, Qt-free core build and core ctest (-j 16); logs in `.autonomy/evidence/MG-352/`
- [ ] T015 Commit the feature (spec artifacts, code, tests, evidence)

## Dependencies

T001 → T002-T004 (parallel) → T005 → T006 → T007 → T008 → T009 → T010 → T011/T012 → T013/T014 → T015.

## Requirement mapping

| Requirement | Tasks / tests |
|---|---|
| FR-001, FR-002, FR-006, FR-007 | T008; upgradePublishesVerifiedCopy, currentAndFreshWriteNoCopy, multiStepUpgradeOneCopy |
| FR-003 | T008; unusableRootRefusesUnchanged |
| FR-004, FR-009 | T009; failureAtEveryStatementKeepsOriginal, processKillInsideMigrationKeepsOriginal |
| FR-005 | T011; newerSchemaRefusedUnchanged |
| FR-008 | T002, T006 |
| FR-010 | separate root (T006 constant) |
| FR-011 | messages asserted path-free in T003 |

## Optional real validation (separate, not claimed)

- Hardware power cut during an upgrade (MG-351 scope; not performed).
- Opening the safety copy with an actual older MidiGenesis release (not performed).
