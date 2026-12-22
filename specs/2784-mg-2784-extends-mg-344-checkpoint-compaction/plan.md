# Implementation Plan: Close compaction and read-only fallback (MG-2784, extends MG-344)

**Branch**: `feat/r7-g028-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2784-mg-2784-extends-mg-344-checkpoint-compaction/spec.md`

## Summary

MG-344 folds the journal with PASSIVE/TRUNCATE checkpoints while the song is open; nothing tidies the helper files on
close and nothing helps a read-only opener when they are missing. This feature adds to the SQLite store (mg_workspace_qt):
(1) `closeCompacted()`: an explicit close that folds the journal (TRUNCATE), asks the engine to leave write-ahead logging
(switch to the rollback journal, allowed only with exclusive use), closes the connection and reports done / deferred /
not applicable with one plain sentence; (2) a read-only fallback in `open()`: when a read-only open of a write-ahead
song fails and both helper files are missing, it opens the file again as unchangeable (no locks, no helper files),
marks `readOnlyFallback` in the diagnostics with a plain notice, and keeps refusing every write. A test-only option
simulates the platform failure. The default open/close paths are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets; GCC/Clang CI)
**Primary Dependencies**: mg_workspace_qt (SqliteWorkspaceStore, QtSql QSQLITE driver), mg_core (service)
**Storage**: SQLite workspace files in a QTemporaryDir
**Testing**: `mg_qt_tests mg2784_close_compaction ac01|ac02` as `backlog.r8_511.ac01`, `backlog.r8_511.ac02`; plus
existing `test_workspace_journal`, `test_workspace_store*`, `test_fault_disk_access`, `test_workspace_disk_faults`
**Target Platform**: Windows x64 (record); Linux/macOS CI (the fallback is the macOS fix)
**Project Type**: desktop application libraries
**Performance Goals**: close compaction under 1 s on a 1 MB journal
**Constraints**: never deletes rows; never automatic; no path in texts; Windows default output byte-identical
**Scale/Scope**: 2 public methods/fields on the store, 1 options field, 1 test program

## Constitution Check

- Qt-free core: changes are in mg_workspace_qt only; mg_core untouched. PASS.
- Durable history, no deletion: compaction uses engine checkpoints and a journal-mode switch only; asserted by counts and
  integrity. PASS.
- Human control ("never automatic without the person knowing"): explicit call, report returned. PASS.
- Privacy: report and notice sentences are fixed texts without paths. PASS.
- Offline: no network. PASS.
- Byte-identity: default open/close unchanged; the new option defaults off. PASS.

Post-design re-check: PASS.

## Project Structure

```text
specs/2784-mg-2784-extends-mg-344-checkpoint-compaction/ (plan, research, data-model, quickstart, contracts/close-compaction.md, checklists, tasks)
include/midigenesis/workspace_qt/sqlite_store.h      # CloseCompaction, closeCompacted(), SqliteOptions::simulateMissingSidecarFailureForTest, diagnostics flag
src/workspace_qt/sqlite_store.cpp                    # implementation
tests/workspace_qt/mg2784_close_compaction.cpp       # ac01, ac02
tests/qt/CMakeLists.txt                              # registration (shared file)
```

## Design

- `closeCompacted()`: refuses with `ws.store.busy` inside a transaction (nothing changes); read-only store → outcome
  not_applicable ("This window opened the song read-only, so there was nothing to tidy."). Otherwise TRUNCATE
  checkpoint (folded frames recorded), then `PRAGMA journal_mode=DELETE`: result "delete" → done; result "wal" or a busy
  error → deferred ("The song is still open elsewhere, so its journal files stay until it is closed there."). Then the
  connection is closed and removed in all cases; the store is unusable afterwards (later calls fail with
  `ws.store.closed`). Done also checks that `<file>-wal` and `<file>-shm` are gone (`sidecarsRemoved`). Done sentence:
  "The song file was tidied on close: its journal was folded in and its helper files removed; no version changed."
  A song already in the rollback journal → done with nothing to remove.
- Read-only fallback: in `open()` with `readOnly`, after a failed `db.open()` (or the simulated failure), when the file's
  header says write-ahead (bytes 18 and 19 equal 2) and neither helper file exists, reopen with
  `QSQLITE_OPEN_URI;QSQLITE_OPEN_READONLY` on `file:<url>?mode=ro&immutable=1`. Success sets `readOnlyFallback` and the
  notice "The song was opened read-only without its journal helper files; nothing can be changed in this window." The
  simulation option applies only to read-only opens; a writable open never falls back.
- **ac01**: seed (several versions via WorkspaceService, two checkpoints, enough data that the journal holds pages);
  count head/versions/checkpoints/events; (i) second connection open (another read-only store) → deferred, header
  still write-ahead, counts unchanged, second reads the head; (ii) close second, compact → done, sidecarsRemoved, header
  bytes 18/19 == 1, counts and integrity equal; (iii) a writable reopen returns to write-ahead (header 2) with the same
  counts; (iv) sentences have no path. Planted control: compaction without the journal switch (MG-344 behaviour) leaves
  the header at 2 → CHECK fails.
- **ac02**: (i) after compaction a read-only open with no helper files works, no helper file created, head and music
  equal, write refused; (ii) a write-ahead song (closed normally, helper files removed by the engine) opened read-only
  with the simulation → fallback used, notice plain, head/music equal, a write refused with `ws.store.read_only`, file
  bytes (SHA-256) unchanged; (iii) writable open with the simulation → no fallback (opens normally since the simulation
  is read-only only, `readOnlyFallback` false). Planted control: fallback removed → (ii) open fails → CHECK fails.

## Complexity Tracking

None.
