# Implementation Plan: Looking at an open song file never makes the program lose its locks on it (MG-4167)

**Branch**: `fix/mg-4167-song-locks` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4167-mg-4167-song-file-read-keeps-locks/spec.md`

## Summary

On POSIX systems closing any descriptor of a file drops every record lock the process holds on it. MG-2784's
`walWithoutSidecars` reads the song's header with a QFile before every read-only open, so a read-only open while this
process has the song open for writing drops the writer's shared lock; another program closing the song then thinks it is
the last user and deletes `-wal`/`-shm`, and the next save is lost. The fix, all in `src/workspace_qt/sqlite_store.cpp`:

1. `SqliteWorkspaceStore::open` runs the normal open first; the fallback check runs only after a read-only open failed.
2. `walWithoutSidecars` looks at `-wal` and `-shm` by name first (a stat, no open), then refuses when this process has
   the song open (the open-songs list), and only then reads the header.
3. A process-wide open-songs list (mutex, canonical path -> count) is filled in `openImpl` for every connection that is
   not an unchangeable one, and emptied in the destructor and in `closeCompacted`; `songOpenInThisProcess(path)` is the
   public question (sqlite_store.h).
4. `closeCompacted` removes the left-over `-shm` while it holds `BEGIN EXCLUSIVE` after the switch to the rollback
   journal, then rolls back and closes; when the exclusive lock is refused nothing is removed.
5. Two test-only options: `headerReadFirstForTest` (today's order, the planted fault) and `closeCompactionRemovalForTest`
   (called at the removal, under the lock).

## Technical Context

**Language/Version**: C++20, Qt 6 (QtCore, QtSql) in mg_workspace_qt; mg_core untouched (stays Qt-free)
**Primary Dependencies**: SQLite through Qt's QSQLITE driver (Qt's bundled build on Windows and Linux; on
macOS Apple's system SQLite with Homebrew's Qt, and most likely Qt's bundled build with the Qt of qt.io on macos-ci)
**Storage**: the song database file and its `-wal`/`-shm` helper files
**Testing**: new program `mg4167_song_locks` in the mg_qt_tests runner (tests/workspace_qt/mg4167_song_locks.cpp) and a
POSIX probe program `song_lock_probe` (tests/tools/song_lock_probe.cpp) in the same runner; the existing MG-2784 tests and
`test_fault_disk_access` unchanged
**Target Platform**: Windows (record), Linux (where the fault shows), macOS (Apple's SQLite keeps its lock, another may lose it)
**Project Type**: desktop studio, storage layer
**Performance Goals**: no added cost on a successful read-only open (the fallback check moves off that path)
**Constraints**: Windows outputs byte-identical; no new dependency; test-time only programs; offline
**Scale/Scope**: one source file, one header, one new test program, one probe program, registration

## Constitution Check

- I. Native toolchains: CMake, MSVC/GCC/Clang, Windows of record; POSIX code behind `#ifndef _WIN32` in the probe only. Pass.
- II. Local-first, deterministic core: mg_core is not touched; nothing goes on the network. Pass.
- III. Modular engines: the change stays in mg_workspace_qt behind the store's existing interface; one new free function.
  Pass.
- V. Proportionate verification: two real processes, a planted fault (today's order), Windows skip stated, the MG-2784 and
  MG-563 tests unchanged. Pass.
- VI. Honest claims: the spec says which system turns which check red (Linux both, macOS either answer in the planted
  order, Windows none). Pass.
- Studio 2.0 durable composition: the fault loses saves; the fix keeps every save that is reported saved. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4167-mg-4167-song-file-read-keeps-locks/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/song-locks.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace_qt/sqlite_store.h   songOpenInThisProcess, headerReadFirstForTest, closeCompactionRemovalForTest
src/workspace_qt/sqlite_store.cpp                 open order, walWithoutSidecars, open-songs list, closeCompacted removal
tests/workspace_qt/mg4167_song_locks.cpp          ac01, ac01_save, ac02, ac03
tests/tools/song_lock_probe.cpp                   second program: F_GETLK on the shared range (POSIX)
tests/qt/CMakeLists.txt                           program and test registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   only if the core filter drops a new name (it does not: Qt tests)
```

**Structure Decision**: everything stays in the storage layer and its test runner; no GUI or CLI change.

## Complexity Tracking

None.

## Results

- Windows (slot build of 53de31f0e0, `evidence/windows-targeted.log`): 8 of 8 targeted tests pass, among them
  backlog.mg4167.ac01, ac01_save, ac02 and ac03, backlog.r8_511.ac01/ac02, workspace.mg2784_fallback_guard and
  test_fault_disk_access. ac01 prints its skip line on Windows (no POSIX record locks). Qt-runner area, 498 tests
  (`evidence/windows-qt-area.log`): 496 pass, 1 skipped as before; the two failures (backlog.mg4067.ac02_cancel_keeps_unused,
  cli.r6_consent_single_store, both tier_gate) pass alone and are load faults outside this feature (fix/q-load-tests,
  MG-4201).
- Linux: linux-ci run 51207429860 on 53de31f0e0 passed, backlog.mg4167.ac01 (planted header-first order caught: lock
  "free"), ac01_save (the planted order loses the other connection's save; today's order keeps both sidecars), ac02 and
  ac03 among them. The WSL probe before the change (`evidence/wsl-getlk.log`): held, held after a read-only open, free
  after a plain open and close.
- macOS: Apple's SQLite keeps the lock in both orders (Mac probe 2026-12-22 19:23), so ac01 first expected "held" for the
  planted order there (a1c3c277a3, with the unused-function fix 846546e051). macos-ci 52902340679 on 2f0b813928 was red at
  this line: the runner's Qt lost the lock in the planted order. Since c4866285c7 ac01 takes either answer there and names it;
  the check of the product's own order is unchanged. A macos-ci run of ac01 with that mend is still to come (T013). ac01_save
  passed (skipped) in macos-ci 52944965663.
