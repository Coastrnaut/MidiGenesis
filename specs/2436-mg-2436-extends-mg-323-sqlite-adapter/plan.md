# Implementation Plan: Unicode title survives a workspace schema migration (MG-2436)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only. A new QtTest program `sqlite_unicode_migration_check` (tests/qt/sqlite_unicode_migration_check.cpp) registered with
`mg_add_backlog_qtest(backlog.r8_163.ac01_unicode_title_after_migration sqlite_unicode_migration_check ...)` in
tests/qt/CMakeLists.txt beside the MG-323 block (~131), linking mg_workspace_qt and Qt6::Sql.

For each of the two titles (spec clarifications):

1. `SqliteWorkspaceStore::open` + `WorkspaceService::create(store, title)`; commit 3 versions whose track names also carry
   Unicode; record the title bytes, head token and every version's content hash.
2. Close; downgrade to schema 4 through a separate raw SQLite connection, with exactly the statements of
   `upgradesVersionFourWorkspaceInPlace` (tests/workspace_qt/test_workspace_sqlite.cpp ~507-521), copied with a comment naming
   that source so a new migration is added to both; assert `PRAGMA user_version` is 4.
3. Reopen (upgrade in place): `diagnostics().userVersion == kSchemaVersion`; `WorkspaceService::open` → `info().title` bytes,
   head and hashes equal; `integrityProblems()` empty.
4. Close and reopen once more; same comparison.
5. Planted: on a copy of the file, `UPDATE workspace SET title = ?` with the lossy Latin-1 rendering; the same comparison
   function must report "title differs" (the test fails if it does not).

The comparison is one function `compareRecord(expected, actual) -> std::vector<std::string>` (differences in plain words),
used by the real and planted cases. No product change unless step 3 or 4 finds a loss (FR-004); then the fix goes in
src/workspace_qt/sqlite_store.cpp with stored workspaces still opening unchanged.

## Technical Context

**Language/Version**: C++20, Qt 6 (Test, Sql)

**Primary Dependencies**: `SqliteWorkspaceStore` (mg_workspace_qt), `WorkspaceService::{create, open, commit, history, info}`

**Storage**: SQLite workspace files in a QTemporaryDir

**Testing**: CTest name `backlog.r8_163.ac01_unicode_title_after_migration`; rerun `^test_workspace_sqlite$`

**Target Platform**: Windows x64 record; Linux and macOS

**Project Type**: test program

**Performance Goals**: runs in under 10 s

**Constraints**: mg_core untouched; titles within ids.h `kMaxTitleBytes` (256)

**Scale/Scope**: one test file, one registration

## Constitution Check

- Qt only in the adapter and the test; mg_core unchanged. PASS.
- Stored projects replay unchanged: the test proves it across the migration. PASS.
- Planted negative included. PASS.

Re-check after design: PASS.

## Project Structure

```text
tests/qt/sqlite_unicode_migration_check.cpp
tests/qt/CMakeLists.txt        # one mg_add_backlog_qtest line + link
```

## Complexity Tracking

The schema-4 downgrade statements are duplicated from the MG-323 test (the gated test is not edited); the comment names it.
