# Tasks: Looking at an open song file never makes the program lose its locks on it (MG-4167)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-locks.md, quickstart.md
**Tests**: requested by the spec (FR-003, FR-004, FR-007, FR-008, SC-001..SC-006).

## Phase 1: Setup

- [x] T001 Bind the feature folder: .specify/feature.json points at specs/4167-mg-4167-song-file-read-keeps-locks (restored to main's value at merge); ledger row MG-4167 was added by the lead (done: .specify/feature.json in the branch; restore main's value at merge)

## Phase 2: Foundational (the open-songs list)

- [x] T002 Add the open-songs list ("`std::mutex`, `std::map<QString canonicalPath, int count>`") and `Impl::openKey` in src/workspace_qt/sqlite_store.cpp; register in `openImpl` after a successful open for every connection that is not an immutable fallback; unregister once in the destructor and in `closeCompacted` (done 53de31f0e0: g_openSongs/openSongKey/addOpenSong/removeOpenSong; destructor and closeCompacted remove after the close)
- [x] T003 Declare `bool songOpenInThisProcess(const std::string& path)` and the test options `headerReadFirstForTest`, `closeCompactionRemovalForTest` in include/midigenesis/workspace_qt/sqlite_store.h; implement the question in src/workspace_qt/sqlite_store.cpp (missing file -> false) (done: sqlite_store.h songOpenInThisProcess, headerReadFirstForTest, closeCompactionRemovalForTest)

## Phase 3: User Story 1 - a save made while the song is looked at read-only is kept (P1)

**Independent test**: `backlog.mg4167.ac01` and `backlog.mg4167.ac01_save` (contracts/song-locks.md).

- [x] T004 [US1] Reorder `SqliteWorkspaceStore::open` in src/workspace_qt/sqlite_store.cpp: the normal open first, the fallback decision only after a failed read-only open; `simulateMissingSidecarFailureForTest` decided by the helper files' names; `headerReadFirstForTest` restores the old pre-open header read (planted fault) (done: open() normal open first; simulate decided by sidecarByName; planted walWithoutSidecarsHeaderFirst)
- [x] T005 [US1] Rewrite `walWithoutSidecars` in src/workspace_qt/sqlite_store.cpp: `-wal`/`-shm` by name first, then `songOpenInThisProcess`, only then the header read (done: sidecarByName, songOpenInThisProcess, then walHeader)
- [x] T006 [P] [US1] Write the probe program tests/tools/song_lock_probe.cpp (POSIX: `lock <db>` prints the F_GETLK answer for a write-lock request on 0x40000002 + 510 bytes and the holder pid; `head <db>` opens read-only through the store and prints the main head; Windows: prints skipped) (done: tests/tools/song_lock_probe.cpp lock/hold/head)
- [x] T007 [US1] Write cases ac01 (before/after a read-only open in the writer's process, both normal and planted order) and ac01_save (Linux: holder process, read-only open and close, holder exits, both helper files exist, commit, a third process reads the head) in tests/workspace_qt/mg4167_song_locks.cpp (done: ac01, ac01_save; Windows: skip lines, passed)

## Phase 4: User Story 2 - the read-only fallback still opens a song without helper files (P1)

**Independent test**: `backlog.mg4167.ac02` plus `backlog.r8_511.ac01`, `backlog.r8_511.ac02`, `workspace.mg2784_fallback_guard` unchanged.

- [x] T008 [US2] Write case ac02 in tests/workspace_qt/mg4167_song_locks.cpp: list counts (open, relative path, two stores, close, closeCompacted, immutable fallback not counted); the fallback of a song not open here still works; a failed read-only open (simulated) of a song open here returns the first error (done: ac02 passed on Windows)

## Phase 5: User Story 3 - every plain look at a song file is known and safe (P2)

**Independent test**: `backlog.mg4167.ac03`.

- [x] T009 [US3] Make the close compaction's `-shm` removal safe in src/workspace_qt/sqlite_store.cpp: after the switch to "delete", `BEGIN EXCLUSIVE`, call `closeCompactionRemovalForTest`, remove `-shm` only when the journal mode is "delete" and no `-wal` exists, `ROLLBACK`, close; a refused lock removes nothing (done: BEGIN EXCLUSIVE, hook, mode "delete" and no -wal, ROLLBACK, close)
- [x] T010 [US3] Write case ac03 in tests/workspace_qt/mg4167_song_locks.cpp: the source check over src/ (the header magic read only in sqlite_store.cpp and backup.cpp) and the removal under the exclusive lock (a second connection's write is refused inside the hook; afterwards the song opens and writes normally) (done: ac03 passed on Windows; signature only in walHeader, the backup copy check reads bytes 60-63 without it)

## Phase 6: Polish

- [x] T011 Register `mg4167_song_locks` and `song_lock_probe` in the mg_qt_tests runner and the four tests `backlog.mg4167.{ac01,ac01_save,ac02,ac03}` in tests/qt/CMakeLists.txt (probe path passed as a compile definition) (done: tests/qt/CMakeLists.txt, four tests)
- [x] T012 Build mg_qt_tests (targeted, -j 5 while a gate runs) and run the four new tests plus `backlog.r8_511.*`, `workspace.mg2784_fallback_guard` and the fault disk access tests; keep the log under specs/4167-mg-4167-song-file-read-keeps-locks/evidence/ (done on 53de31f0e0: 8 of 8 targeted; all 498 mg_qt_tests tests without the history label: 495 passed, 1 skipped as before, 2 tier_gate tests failed under load and passed alone, evidence/windows-qt-area.log)
- [ ] T013 Run the planted check: ac01 must report the planted order caught on Linux (linux-ci) and name its answer to the planted order on macOS (held or lost, both pass), and say skipped on Windows; record the linux-ci run id in plan.md Results
  Linux done: linux-ci 51207429860 (plan.md Results); Windows prints the skip line; macOS run still open: macos-ci 52902340679 on 2f0b813928 was red here, because ac01 expected the lock held in the planted order; mended in c4866285c7, no macos-ci run with the mend seen yet
- [X] T014 Write plan.md Results (test lines, platforms) and keep the spec's Inventory current with any line moves

## Dependencies

T001 -> T002 -> T003 -> (T004, T005) -> T007; T006 parallel with T004/T005; T008 after T005; T009 after T003; T010 after T009; T011 after T006-T010; T012 -> T013 -> T014.
MVP: Phase 3 (US1) on top of Phase 2.

## Gate 4c review (2026-12-25)

- T013 open: no linux-ci run id of the planted check is recorded in plan.md Results (Windows results only).
