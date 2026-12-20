# Tasks: Older songs and portable archives open unchanged (MG-1834)

**Input**: spec.md, plan.md, contracts/open-unchanged.md
**Tests**: requested by the acceptance (two ledger CTest names).

## Phase 1: Foundational

- [x] T001 tests/workspace_qt/test_older_song_open.cpp helpers: source song (three versions on main, one on a second
  branch) in a current-format file; per-version table (revision id, content hash, score hash, SMF bytes from
  compositionToSmf + writeSmf); format-1 file built from the embedded migrations with every source row copied into the
  columns format 1 has, format number 1

## Phase 2: User Story 1 - older song opens with the same music (P1)

- [x] T002 [US1] Slot `olderFormatOpensUnchanged` in tests/workspace_qt/test_older_song_open.cpp: open the format-1 copy
  writable (migrates), every version equal to the source; planted: a version whose pitch is changed in memory is reported
  as a mismatch by the same comparison
- [x] T003 [US1] Same slot: a file whose format number is above this build is refused writable and read-only with
  `ws.schema.newer`, file hash unchanged
- [x] T004 [US1] Same slot: a classic .mgproj saved by the core saver, read back by readLegacy and imported with
  importLegacy: the imported version's SMF bytes equal the project's

## Phase 3: User Story 2 - archive on a second root (P1)

- [x] T005 [US2] Slot `archiveOpensOnSecondRoot` in tests/workspace_qt/test_older_song_open.cpp: export the source song
  (exportArchive), import under another root (importArchiveAsNewWorkspace); every version's content and score hash and
  each branch head's SMF bytes equal
- [x] T006 [US2] Same slot: a copy with one byte of the stored song data flipped is refused (error code reported) and no
  target folder remains

## Phase 4: Registration and run

- [x] T007 Register `backlog.cap_0329.ac01_open_older_project_later_build` (slot olderFormatOpensUnchanged) and
  `backlog.cap_0329.ac02_open_portable_archive_second_machine` (slot archiveOpensOnSecondRoot) in
  tests/workspace_saving.cmake, offscreen, RUN_SERIAL, TIMEOUT 300
- [x] T008 Build mg_qt_tests and run both tests

## Dependencies

T001 before T002-T006; T007 after the file; T008 last. MVP: Phase 1-2.

## Phase 5: Convergence

- [ ] T009 Add a planted check to slot `archiveOpensOnSecondRoot` in tests/workspace_qt/test_older_song_open.cpp: a note changed in the received song's branch head is reported by the same comparison, so backlog.cap_0329.ac02 can fail per FR-006 (partial)
