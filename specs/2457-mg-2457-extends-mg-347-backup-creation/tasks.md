---

description: "Task list for MG-2457 (backup and restore prove the restored song is the same song)"
---

# Tasks: MG-2457 Backup and restore prove the restored song is the same song

**Input**: Design documents from `specs/2457-mg-2457-extends-mg-347-backup-creation/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/backup-restore-check.md, quickstart.md

**Tests**: the feature is a test program (`backlog.r8_184.ac03..ac05`).

## Phase 1: Setup

- [ ] T001 Create tests/workspace_qt/mg2457_backup_restore.cpp. It needs the case dispatch (`ac03` | `ac04` | `ac05`), QCoreApplication with a QTemporaryDir, the deterministic id generator and clock (fixed clock, LCG random, as in tests/workspace_qt/mg2447_atomic_components.cpp) and open helpers through `sqliteStoreOpener()`.

## Phase 2: Foundational

- [ ] T002 In tests/workspace_qt/mg2457_backup_restore.cpp, add these helpers. Each reads one read transaction at a time and releases it before any service call.
  - The fixture builder: song on main with edits, alternative "Darker" with an edit, a pending and a rejected suggestion with their task and session, and an optional named version. Parameters set one suggestion's content and one note's velocity, for the twins.
  - The comparison lists of data-model.md: VersionIdentity, SuggestionLinkage, HeadSet, NamedSet, TrackDigest.
  - A `firstDifference` printer.
  - Backup and restore helpers that also check the no-write evidence of FR-010: the backup still verifies with the same file hash, and the original's summary is unchanged.

## Phase 3: User Story 1 - A restored workspace holds the same suggestions (P1)

**Independent Test**: `backlog.r8_184.ac03`.

- [ ] T003 [US1] Case ac03 in tests/workspace_qt/mg2457_backup_restore.cpp:
  - Build the original, back it up and restore it as a new workspace.
  - VersionIdentity and SuggestionLinkage equal the original's, element by element.
  - Build the twin with a different content for one suggestion and back it up and restore it. Its VersionIdentity and HeadSet equal the original's, and its SuggestionLinkage differs at exactly that suggestion.

## Phase 4: User Story 2 - A named snapshot restores to the same song, track by track (P1)

**Independent Test**: `backlog.r8_184.ac04`.

- [ ] T004 [US2] Case ac04:
  - The original has two tracks and a named version. Make a backup with reason Named and label "before mix".
  - listBackups shows it with reason named and that label, and verifyBackupFolder passes.
  - Restore it. HeadSet, NamedSet and TrackDigest equal the original's.
  - Build the velocity twin and restore it. Version, track and note counts are equal, and TrackDigest differs and names the track.

## Phase 5: User Story 3 - A backup taken during an edit is refused or exact (P1)

**Independent Test**: `backlog.r8_184.ac05`.

- [ ] T005 [US3] Case ac05, busy refusal and exact heads:
  - With a live write transaction open, createBackup fails with ws.store.busy, and the backup root has no entries (no published folder, no `.staging-*`).
  - After each of 3 acknowledged main edits and 1 alternative edit, a backup's HeadSet equals the live one and its versions include every acknowledged version.
- [ ] T006 [US3] Case ac05, refusals and deletion:
  - Flip one byte in a published backup.sqlite. verifyBackupFolder gives ws.backup.hash, restore fails with a ws.backup.* error, and the target does not exist.
  - Restore into an existing folder that holds a marker file. It fails with ws.restore.exists, and the folder listing and the marker bytes are unchanged.
  - Delete one backup folder. The live summary is equal before and after.
- [ ] T007 Register `backlog.r8_184.ac03`, `backlog.r8_184.ac04` and `backlog.r8_184.ac05` in tests/qt/CMakeLists.txt beside the MG-2447 block (mg_test_program, link mg_core mg_workspace_qt Qt6::Core, PASS_REGULAR_EXPRESSION "mg2457_backup_restore acNN: OK", TIMEOUT 300, offscreen environment).

## Phase 6: Polish

- [ ] T008 Reconfigure, then build mg_qt_tests through the build token. Run `^backlog\.r8_184\.ac0[345]$` plus `^(test_workspace_backup|test_workspace_restore|core\.workspace_backup.*|core\.workspace_restore.*)$` through the test token, and fix failures.

## Dependencies

T001 -> T002 -> T003, T004, T005 -> T006 -> T007 -> T008. Every task edits one file, so they run one after another.

## Implementation Strategy

The MVP is US1 (T001-T003, T007). US2 and US3 add their cases to the same program.
