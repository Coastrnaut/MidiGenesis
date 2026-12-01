# Implementation Plan: MG-347 Backup creation

**Branch**: `worktree-agent-a9d39b3f4f9744adb` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A backup is a consistent snapshot written by the database engine itself into a new file (`VACUUM INTO`, ADR 0001
decision B: the Qt SQL driver gives no incremental backup interface), never a copy of the live file. Qt-free
`mg::ws::createBackup` (new `backup.h`) stages the snapshot in `<root>/.staging-<name>/`, has the store write it through
a new storage-port method, scrubs the excluded transcript tables in the copy only, hashes the file, opens the copy
read-only through a caller-supplied opener, runs the store's integrity report (integrity_check, foreign_key_check,
blob re-hash), recomputes a snapshot summary (identity, schema version, branch heads, version ids, blob digest, counts)
from the copy, checks the workspace identity against the live store, writes `manifest.json` (mg.backup/1), re-hashes
the file (verification must not change it) and publishes by renaming the staging directory to `<root>/<name>/`. Any
failure removes the staging directory; nothing is ever overwritten. `listBackups(root)` reads published manifests.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (store port, ids, blob hashes, Json, `sha256Hex` streaming helper);
mg_workspace_qt SqliteWorkspaceStore (Qt Core + Qt Sql) for the engine snapshot and integrity report
**Storage**: no schema change, no migration. New storage-port virtuals with not-supported defaults:
`WorkspaceStore::snapshotInto(path, excludedTables)`, `WorkspaceStore::integrityProblems()` (SQLite already had it,
now an override), `StoreReader::inventory()` (version ids in sequence order, sorted blob hashes, record counts, schema
version). Memory store implements `inventory()` (for core summaries); the SQLite reader implements all three.
**Testing**: `core.workspace_backup_standalone` (Qt-free: manifest codec round trip and canonical bytes; summary of a
memory store; createBackup orchestration with a scripted store and opener: publish, no overwrite, failure at
snapshot / open / integrity / identity / manifest write leaves no published or staging directory; label and root
validation; list reports an unreadable manifest as invalid); `test_workspace_backup` (Qt, real SQLite files: committed
versions kept only in the write-ahead journal (journal maintenance not run, `walBytes > 0` checked) while a second
reader connection holds a snapshot; backup → manifest equals the recomputed one; copy opened in a new folder: every
live version id present and decoding equal, heads equal; transcripts table empty in the copy while the live one keeps
its row; backup folder holds exactly `backup.sqlite` and `manifest.json`; corrupted copy rejected; read-only opener
can back up; live database content unchanged (event count, heads)).
**Target Platform**: Windows x64 | **Project Type**: desktop app + Qt-free core
**Performance Goals**: 100-version workspace backed up and verified in < 10 s (measured, reported in evidence)
**Constraints**: no network; never overwrite; no user text in paths; no personal paths in errors
**Scale/Scope**: workspace databases up to the engine limits; hashing streams the file in 1 MiB chunks

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain (MSVC, CMake, Qt 6) | Pass |
| II Qt-free, offline core | Pass: orchestration and manifest in mg_core; engine calls in mg_workspace_qt |
| III Modular | Pass: storage-port extension with defaults; HealthGuardedStore forwards |
| IV Bounded input | Pass: label <= 120 bytes, manifest <= 64 MiB read limit, version list bounded by the store |
| V Test-first | Pass: red-phase log before implementation |
| VI Honest evidence | Pass: real SQLite files; no power-cut claim |
| VII Privacy | Pass: transcript tables scrubbed from the copy by default; no keys in the workspace |
| Studio 2.0 durability | Pass: consistent snapshot, verified, never the live file |

Post-design re-check: pass.

## Thread and transaction boundaries

`createBackup` runs on the thread that owns the live store (SQLite connections are thread-bound). `snapshotInto` is
refused while a transaction is open on that connection (`ws.store.busy`); the engine statement reads one consistent
snapshot (a read transaction) and does not block other writers in WAL mode. The copy is opened by the opener on the same
thread and closed before publishing.

## Interfaces

See [contracts/backup.md](contracts/backup.md) and [data-model.md](data-model.md).

## Project Structure

```text
include/midigenesis/workspace/backup.h        (new)  manifest, summary, createBackup, listBackups
src/workspace/backup.cpp                      (new)
include/midigenesis/workspace/store.h         snapshotInto, integrityProblems, inventory (defaults)
src/workspace/store.cpp                       MemoryReader::inventory
include/midigenesis/workspace/health.h/.cpp   HealthGuardedStore forwards snapshotInto / integrityProblems
include/midigenesis/core/project.h/.cpp       sha256File (streaming)
include/midigenesis/workspace_qt/sqlite_store.h, src/workspace_qt/sqlite_store.cpp   VACUUM INTO, scrub, inventory, opener
tests/core_standalone/workspace_backup_check.cpp (new), tests/workspace_qt/test_workspace_backup.cpp (new)
tests/workspace_saving.cmake                   registration
docs/round3/research/mg-347-backup-creation.md (S700, S701)
```

## Complexity Tracking

None.
