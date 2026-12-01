# Implementation Plan: MG-352 Migration safety

**Branch**: `worktree-agent-a603427acd7d46769` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `migration_safety.h` (mg_core): `classifySchema(tables, userVersion)` (fresh / current / upgrade / newer),
the `mg.migration-backup/1` manifest (canonical JSON, parse with size limit), the unique folder name
`pre-v<from>-to-v<to>-<yyyymmddThhmmssmmmZ>-<8 hex>`, `kMigrationBackupDirectoryName = "migration-backups"` and
`verifyMigrationBackupFolder(dir)` (exactly two files, size and SHA-256 via the MG-347 streaming `sha256File`).
The SQLite adapter's `SqliteWorkspaceStore::open` gains one step between the identity checks and the first pragma: when
the classification says *upgrade* and the open is writable, the adapter runs `VACUUM INTO` a staging folder
`<db folder>/migration-backups/.staging-<name>/backup.sqlite`, opens the copy on a second read-only raw connection
(integrity_check, foreign_key_check, user_version equal to the starting version, application_id), hashes the file,
writes the manifest, re-verifies the folder and renames the staging folder to its final name. Any failure removes the
staging folder and refuses the open with `ws.migration.backup` before any pragma is changed. `migrate()` stays one
BEGIN IMMEDIATE transaction; a new test-only `SqliteOptions::migrationHookForTest(version, statementIndex)` can fail or
pause it. `SqliteOptions::migrationBackupRoot` (default empty = `<db folder>/migration-backups`) lets tests point at an
unusable place. The store exposes the copy published by its open (`SqliteWorkspaceStore::migrationBackup()`).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Core/Sql in the adapter only
**Primary Dependencies**: MG-319 migrations and `planMigrations`, MG-323 adapter, MG-347 `sha256File`
**Storage**: no new schema migration
**Testing**: `core.workspace_migration_safety_standalone` (Qt-free: classification table, manifest round trip and
bounds, folder name, folder verification refusals: missing file, extra file, hash and size mismatch, bad manifest);
`test_workspace_migration` (Qt, real SQLite): v5 fixture built from the embedded migrations 1..5 with rows; upgrade
publishes a verified copy (user_version 5, integrity ok, rows equal) and the song reaches the current version with the
same rows; v1 fixture multi-step; current and fresh produce no copy; a failure injected at every migration statement
leaves v5, rows, integrity ok and the copy; an unusable backup root refuses with `ws.migration.backup` and the file
hash is unchanged; newer schema (current+1) writable and read-only refused with the file hash unchanged; read-only
open of v5 refused without a copy; process kill inside the migration (child `workspace_migration_child`,
TerminateProcess) leaves v5 readable and a later open upgrades
**Constraints**: no absolute paths in messages; never overwrite; no network; no studio-starting test

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: manifest and folder verification in mg_core, engine work in mg_workspace_qt |
| III Modular | Pass |
| IV Bounded input | Pass: manifest size limit, exact folder contents |
| V Test-first | Pass: red log before implementation |
| VI Honest evidence | Pass: the process kill is real; a power cut is not claimed |
| VII Privacy | Pass: local copy only, no paths in errors |
| Studio 2.0 durability | Pass: no silent deletion of history; refusal leaves the file unchanged |

Post-design re-check: pass.

## Interfaces

See [contracts/migration-safety.md](contracts/migration-safety.md) and [data-model.md](data-model.md).

## Thread / transaction boundaries

The safety copy is written on the opening thread before the store is returned; no other connection of this process
writes the file (project lock, MG-324 single writer). `VACUUM INTO` reads one consistent snapshot. All pending
migrations are one transaction; the durability event is recorded after it, as before.

## Project Structure

```text
include/midigenesis/workspace/migration_safety.h      (new, mg_core)
src/workspace/migration_safety.cpp                    (new)
include/midigenesis/workspace_qt/sqlite_store.h       (options, accessor)
src/workspace_qt/sqlite_store.cpp                     (pre-migration copy, hook)
tests/core_standalone/workspace_migration_safety_check.cpp
tests/workspace_qt/test_workspace_migration.cpp
tests/tools/workspace_migration_child.cpp
tests/workspace_saving.cmake                          (registration)
docs/round3/research/migration-safety.md              (new source S770; reused S700, S459)
```

## Complexity Tracking

None.
