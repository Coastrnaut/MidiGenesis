# Implementation Plan: MG-344 Checkpoint compaction

**Branch**: `worktree-agent-a4960a0418cee0193` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add journal maintenance in three layers:

1. **Storage port** (mg_core `store.h`, additive, non-pure virtuals with "not supported" defaults so existing stores are
   unchanged): `journalStatus()` and `checkpointJournal(JournalCheckpointMode)` returning a `JournalStatus` /
   `JournalCheckpointResult`.
2. **SQLite adapter** (mg_workspace_qt): `PRAGMA journal_size_limit = 67108864` set and read back at every writable open
   (refused as ws.store.pragma when it does not take effect); `journalStatus()` reads the journal mode, the `-wal` file
   size, the size limit and `wal_autocheckpoint`; `checkpointJournal()` runs `PRAGMA wal_checkpoint(PASSIVE|TRUNCATE)`
   outside any transaction and returns busy / log frames / folded frames and the sizes before and after.
3. **Qt-free policy and worker** (`journal_maintenance.h`): `decideMaintenance()` (pure thresholds + minimum interval)
   and `JournalMaintainer` (own thread, own store from a `StoreFactory`, one queued request at a time, `run()` returns a
   `std::shared_future` at once; busy or partial folds are "deferred"; never touches the SaveTracker).

The studio document starts a maintainer while a writable workspace is attached; its maintenance connection uses a
short busy timeout (50 ms) so a reset fold never holds the writer lock waiting for readers; a 30 s QTimer requests a
run and a large journal is shown in the status bar. No schema migration (a connection pragma only).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 (Sql for the adapter, Widgets for the studio)

**Primary Dependencies**: mg_core workspace store port, writer_queue StoreFactory; mg_workspace_qt SqliteWorkspaceStore

**Storage**: SQLite WAL (verified FULL, MG-337); new connection pragma journal_size_limit; no migration

**Testing**: `core.workspace_journal_maintenance_standalone` (policy table, bounds, worker with a scripted fake store:
returns at once while the fake blocks, one queued request, busy -> deferred, error passthrough, tracker untouched,
not-supported store); `test_workspace_journal` (Qt, real files: many versions -> passive fold with no readers reduces
the folded/log frames to complete, reset fold truncates the journal to 0 bytes, a reader holding a snapshot -> deferred
with the reader still reading its snapshot, a writer commit during maintenance succeeds, counts and hashes of all
versions/branches/checkpoints/events equal before and after, journal_size_limit read back, fallback/read-only report
not applicable); studio check in `test_studio_checkpoint`-style GUI test is not needed beyond the document wiring smoke
(maintainer started, request returns at once)

**Target Platform**: Windows x64 | **Project Type**: desktop app + Qt-free core | **Performance Goals**: request
returns in < 50 ms | **Constraints**: never on the GUI thread; no VACUUM; no row deletion | **Scale/Scope**: one
maintainer per open writable workspace

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: policy and worker in mg_core; SQL in mg_workspace_qt |
| III Modular | Pass: additive port methods with defaults |
| IV Bounded input | Pass: thresholds validated |
| V Test-first | Pass: red phase logged |
| VI Honest | Pass: deferred reported, not hidden; no power-cut claim |
| VII Privacy | Pass: no paths in reports beyond the workspace's own file sizes |
| Studio 2.0 durable composition | Pass: no history deletion; save status untouched |

Post-design re-check: pass.

## Interfaces

See [contracts/journal-maintenance.md](contracts/journal-maintenance.md) and [data-model.md](data-model.md).

## Thread and transaction boundaries

The maintainer owns one store connection created and destroyed on its own thread (MG-323 thread-owned connections).
`checkpointJournal` runs outside any transaction on that connection. PASSIVE never waits; TRUNCATE waits at most the
maintenance connection's busy timeout (50 ms) and otherwise reports busy. The studio thread only posts requests and
reads finished reports.

## Project Structure

```text
include/midigenesis/workspace/store.h                   (JournalStatus, JournalCheckpointMode/Result, 2 virtuals with defaults)
include/midigenesis/workspace/journal_maintenance.h; src/workspace/journal_maintenance.cpp   (new, mg_core)
include/midigenesis/workspace_qt/sqlite_store.h; src/workspace_qt/sqlite_store.cpp            (pragma, status, fold)
src/gui/document.{h,cpp}; src/gui/mainwindow.cpp        (maintainer while attached writable; 30 s request; warning)
tests/core_standalone/workspace_journal_maintenance_check.cpp; tests/workspace_qt/test_workspace_journal.cpp
tests/workspace_saving.cmake
docs/round3/research/mg-344-checkpoint-compaction.md; sources S644, S645; reuse S360, S361
```

## Complexity Tracking

Two non-pure virtuals on the store port (defaults "not supported") instead of a separate interface: the maintainer
must work from the same StoreFactory as the writer queue; memory and other stores keep compiling unchanged.
