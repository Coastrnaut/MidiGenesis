# Tasks: Unicode title survives a workspace schema migration (MG-2436)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test-contract.md

**Test regex**: `^backlog\.r8_163\.` (new) plus the rerun `^test_workspace_sqlite$`

**Start**: the ledger marks MG-2436 owner-start; implement only after the owner's start.

## Phase 1: Setup

- [X] T001 Read tests/workspace_qt/test_workspace_sqlite.cpp: the `Raw` connection class (~63), `dbPath`/`utf8` helpers (~99) and the schema-4 downgrade statements in `upgradesVersionFourWorkspaceInPlace` (~507-521)

## Phase 2: Foundational

- [X] T002 Create tests/qt/sqlite_unicode_migration_check.cpp (QtTest, QTemporaryDir) with a local `Raw` connection, the two titles from data-model.md ("Cafe\u0301 夜曲 🎹" and 64 x U+1F3B9 = 256 bytes, the ids.h `kMaxTitleBytes` limit), a `RecordSnapshot` (title bytes, head token, version sequence to content hash) and `compareRecord(expected, actual)` returning the differences in plain words
- [X] T003 Copy the schema-4 downgrade statements into a `downgradeToSchema4(path)` function with a comment naming the source test and asking that any new migration be added to both; it asserts `PRAGMA user_version` reads 4 afterwards (2026-12-24: the first run, C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log, failed with "duplicate column name: max_call_cost_micros": the copy lacked the three 0012 (MG-2529) drops of the source test; added in 921c126052)

## Phase 3: User Story 1 - Title unchanged across the upgrade (P1)

**Independent test**: `backlog.r8_163.ac01_unicode_title_after_migration`

- [X] T004 [US1] Slot `titleSurvivesUpgrade` (data-driven over both titles): create the workspace with the title, commit 3 versions whose track names hold Unicode, take the RecordSnapshot, close, `downgradeToSchema4`, reopen: `diagnostics().userVersion == kSchemaVersion`, `compareRecord` empty, `integrityProblems()` empty; close and reopen again, `compareRecord` empty (FR-001, FR-002, SC-001)
- [X] T005 [US1] Slot `plantedLossyTitleRejected`: on a copy of an upgraded file, `UPDATE workspace SET title = 'Caf? ?? ?'` through `Raw`; `compareRecord` must name the title (FR-003, SC-002)
- [X] T006 [US1] If T004 fails on the real path, fix the loss in src/workspace_qt/sqlite_store.cpp so stored workspaces still open unchanged, and rerun `^test_workspace_sqlite$` (FR-004); otherwise no product change (2026-12-24: T004 passed on the real path, both titles, test-2.log; no product change)

## Phase 4: Polish

  Note (2026-12-23, group 2; started under the owner's 19:19 "start agents building all the prewritten features"):
  T001-T005 and T007 written in the code copy (tests/qt/sqlite_unicode_migration_check.cpp, registered in tests/qt/CMakeLists.txt
  after test_workspace_sqlite), not yet built or run, so their boxes stay open. T006 depends on the first run. The planted case is
  the test's own slot plantedLossyTitleRejected (FR-003); the product plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-2436-title-read-latin1.patch (the title read back through Latin-1) must turn titleSurvivesUpgrade red.
- [X] T007 Register in tests/qt/CMakeLists.txt after the MG-323 block (~131): `mg_add_backlog_qtest(backlog.r8_163.ac01_unicode_title_after_migration sqlite_unicode_migration_check qt/sqlite_unicode_migration_check.cpp)` and `target_link_libraries(sqlite_unicode_migration_check PRIVATE mg_workspace_qt Qt6::Sql)`; save the source as UTF-8; re-configure; build through the build token; run `^backlog\.r8_163\.` and `^test_workspace_sqlite$`

## Dependencies

T001 → T002 → T003 → T004 → T005 → (T006 only on a finding) → T007. Single file; no parallel tasks.
