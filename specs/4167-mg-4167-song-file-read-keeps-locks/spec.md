# Feature Specification: Looking at an open song file never makes the program lose its locks on it (extends MG-2784)

**Feature Branch**: `fix/mg-4167-song-locks` (spec folder `specs/4167-mg-4167-song-file-read-keeps-locks`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4167 (row in MidiGenesis-tmp/alloc-4167.tsv, found by linux-ci 51180959974 and the lead). On Linux,
closing any handle of a file drops every record lock the program holds on that file (macOS: it depends on the
SQLite that Qt uses. Apple's own keeps its lock when the same program opens and closes the file, the Mac's probe of
2026-12-22 19:23; a Qt that brings its own SQLite can lose it. The fix applies on every system). The read-only fallback of MG-2784
looks at the song file's first bytes with a plain file handle on every read-only open, also while the same program has
the song open for writing. Another program that then closes the song takes itself for the last user and removes the two
journal helper files; the next save is reported as saved and is lost. Shown on Linux with a made-up database
(MidiGenesis-tmp/lockdrop/lockdrop.py); Windows is not affected.

## Clarifications

### Session 2026-12-22

- Q: When this program already has the song open and a read-only open of it fails, should the program still try the read-only fallback? → A: No; the first error of the read-only open stands. The fallback exists for a song nobody is writing; while this program has it open, it is being written or read through the engine already (FR-002).
- Q: Which of the program's own connections count as "having the song open"? → A: Every connection of the storage layer that is not closed, writable or read-only (both hold record locks), except an unchangeable (immutable) read-only open, which holds none; the list is kept by the song file's canonical path (FR-002, Assumptions).
- Q: How is the left-over index helper file removed safely after a close compaction? → A: While the program still holds the song to itself: after the switch out of write-ahead logging, the connection takes an exclusive lock, removes the left-over index file if no journal file exists, then releases and closes; a writer that wants to open in between waits for the lock (FR-006).
- Q: What does the lock check do on Windows, where closing a handle does not drop locks? → A: It is skipped with the stated reason "Windows locks are not dropped by closing another handle"; the checks of the order and of the open-songs list run on every system (FR-008).

### Session 2026-12-23

- Q: What does the lock check answer with the planted order on each system (independent reader aa4d)? → A: With
  `headerReadFirstForTest` the "after" answer is no lock on Linux (planted fault caught); on macOS both
  answers are right, held or no lock, and the check says which it found; Windows skips. The contract row
  `backlog.mg4167.ac01` says the same. (Corrected 2026-12-31: it said "held in both orders" for macOS. That holds only
  for Apple's SQLite, which Homebrew's Qt uses. The macos-ci runner uses the Qt of qt.io and lost the lock in the planted
  order.) With the product's own order the lock is held on Linux and on macOS, whichever SQLite is used.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A save made while the song is also looked at read-only is kept (Priority: P1)

The person has a song open for writing in the studio. Something in the same program opens the same song read-only (a
second window, a read-only view, a command hosted in the program). Another program that had the song open closes it.
The person saves. The save is in the song file, and any other program reading the song sees it.

**Why this priority**: today the save is reported as saved and is lost on Linux. Losing work silently is the
worst fault the studio can have.

**Independent Test**: two real programs on one made-up song: the writer's own lock on the song file is still held after
a read-only open in the writer's program (a second program asks the system who holds it, before and after); and on
Linux, after the second program closes, both helper files are still there and a third program sees the next save.

**Acceptance Scenarios**:

1. **Given** a song open for writing in program A, **When** program A opens the same song read-only and closes that
   read-only view, **Then** program B, asking the system, still finds A's shared lock on the song file (1 of 1, before and
   after).
2. **Given** the same, and program B had the song open too, **When** B closes the song, **Then** the two helper files are
   still there, A's next save succeeds, and program C reads that save (Linux; on macOS the system's storage engine keeps
   the helper files anyway, so only scenario 1 can fail there).
3. **Given** the order of today (the song file's first bytes read with a plain file handle before the helper files are
   looked at), **When** scenario 1 runs, **Then** it fails on Linux (the planted fault is caught); on macOS the lock may be held or gone in this order,
   depending on the SQLite that Qt uses, and the check says which; on Windows the
   check is reported as not applicable, because Windows locks do not work this way.

---

### User Story 2 - The read-only fallback still opens a song that has no helper files (Priority: P1)

A song that was written with write-ahead logging and closed elsewhere has no helper files. The person opens it read-only
(for example from a read-only folder). The fallback of MG-2784 still opens it read-only and shows the song.

**Why this priority**: the fix must not take back what MG-2784 gave.

**Independent Test**: the existing MG-2784 checks (`backlog.r8_511.ac01`, `backlog.r8_511.ac02`, `workspace.mg2784_fallback_guard`)
pass unchanged.

**Acceptance Scenarios**:

1. **Given** a write-ahead song without helper files and a read-only open that fails for missing helper files, **When**
   the program falls back, **Then** the song opens read-only exactly as in MG-2784.
2. **Given** a song that this program already has open, **When** a read-only open of it fails, **Then** the program never
   opens the song file with a plain file handle to decide on the fallback; the first error stands, or the fallback is
   decided without touching the file.

---

### User Story 3 - Every plain look at a song file is known and safe (Priority: P2)

Engineering can name every place where the program reads, copies or hashes a song database with plain file functions,
and for each say why the program cannot have that file open at that moment.

**Why this priority**: the same fault can hide in other places (hashing, archives, backups, the storage window, the
damage check); the list makes sure it does not.

**Independent Test**: the list in this spec (section Inventory) is checked against the source by reading, and a source
check fails when a new plain open of the live song appears outside the listed places.

**Acceptance Scenarios**:

1. **Given** the Inventory, **When** the source is read, **Then** every plain open of a song database is listed with
   file and line and the reason it is safe.
2. **Given** the close compaction of MG-2784, **When** it removes the left-over index helper file, **Then** no other
   writer can have opened the song between the program's close and the removal.

### Edge Cases

- The moment after a writer has opened the song and before its first read: no helper file exists yet. A read-only open in
  that moment must still not open the song file with a plain handle.
- The song path is spelled differently (relative, symbolic link, different letter case on macOS): the program still
  recognises that it has the song open.
- Windows: record locks are not dropped by closing another handle; nothing changes there, and no Windows output changes.
- The close compaction finds another connection open: it stays "deferred" and removes nothing, as in MG-2784.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The read-only fallback MUST decide by the helper files' names first (no file opened) and MUST open the song
  file with a plain file handle only when neither helper file exists. A read-only open that succeeds MUST NOT open the
  song file with a plain file handle at all (the fallback is decided only after a failed read-only open).
- **FR-002**: The read-only fallback MUST NOT open the song file with a plain file handle while this program has the same
  song open through the storage engine (any connection that is not closed, writable or read-only, any thread; an
  unchangeable read-only open does not count); in that case the first error of the read-only open stands.
- **FR-003**: The writer's shared lock on the song file MUST still be held after a read-only open in the same program,
  checked from a second program.
- **FR-004**: On Linux, after another program closes the song, the helper files MUST still be there, and the next save
  MUST be read by a third program.
- **FR-005**: The read-only fallback of MG-2784 MUST still open a write-ahead song without helper files that this program
  does not have open (MG-2784 AC-2, the five cases of `workspace.mg2784_fallback_guard`).
- **FR-006**: The close compaction MUST remove the left-over index helper file while it still has the song to itself (an
  exclusive lock taken after the switch out of write-ahead logging, released before the close), so that no writer can open
  the song between its close and the removal; with a journal file present, or when the exclusive lock cannot be had,
  nothing is removed and the report says whether both helper files are gone (as in MG-2784).
- **FR-007**: Every place that opens a song database with plain file functions MUST be listed (section Inventory) with the
  reason the program cannot have that file open then; a source check over src/ MUST fail when the SQLite header signature is
  looked for anywhere but the guarded fallback check (Inventory #1); the header bytes read by #2 belong to a copy that
  the program does not have open.
- **FR-008**: The checks MUST use made-up songs in a temporary folder and real separate programs; the lock check is red
  with today's order on Linux (planted fault), accepts either answer to that order on macOS and names it, and is skipped on Windows with the stated reason; the checks of the order
  and of the open-songs list run on every system.
- **FR-009**: `test_fault_disk_access` MUST pass on Linux, Windows and macOS.
- **FR-010**: On Windows no stored file, message, report or other output MUST change; only the order of the checks inside
  a read-only open changes.

### Inventory of plain opens of song databases (FR-007)

Lines are at fb5dd0b012 (audit by reading, 2026-12-22).

| # | Place | Opens | Can this program have that file open then? |
|---|---|---|---|
| 1 | src/workspace_qt/sqlite_store.cpp:1880-1887 `walWithoutSidecars` (read-only open, MG-2784) | the live song (first 100 bytes) | Yes: any read-only open while a writable connection of this program is open (studio window, journal maintainer, writer queue, worker stores). **The fault this feature fixes.** |
| 2 | src/workspace/backup.cpp:210, 225 `openBackupCopy` | a backup or migration copy (header read, copy to a scratch folder) | No: only after the store's own open of that copy failed and was destroyed |
| 3 | src/workspace/backup.cpp:391, 406, 450, 460 `createBackup`, `verifyBackupFolder` | staging and published backup copies (hash) | No: the copy's connections are closed before the hash; the live song is read only through the engine |
| 4 | src/workspace_qt/sqlite_store.cpp:1840 `writeMigrationBackup`; src/workspace/migration_safety.cpp:136 | migration copies (hash) | No: the check connection is closed first |
| 5 | src/workspace/restore.cpp:204, 206 `createRestoredWorkspace` | backup copy into the restore folder, then its hash | No: the checking stores are gone; the new copy is opened afterwards |
| 6 | src/workspace/archive.cpp:299, 398-445 and archive_container.cpp:141, 157, 217 | archive scratch and staging copies | No: fresh copies; the render store is reset first. A person could pick the song file itself as an asset (archive.cpp:339-340); named, not changed here |
| 7 | src/cli_ws/studio_host.cpp:137, 144 `openStudioProject` dry run | the live song and its -wal (copy to a temp folder) | No: a one-command process that opens nothing before it |
| 8 | src/workspace_qt/sqlite_store.cpp:2207 `closeCompacted` | removes -shm (unlink, no open) | Its own connection is closed; another writer can arrive in between: FR-006 |
| 9 | src/gui/storage_dialog.cpp:196-198; src/platform/platform_posix.cpp:154-169; src/cli_ws/ws_cli.cpp:935, 1282 | sizes, modes, existence (no open) | not an open |

### Key Entities

- **Song file**: the song's storage file, with two journal helper files beside it while it is in use with write-ahead
  logging.
- **Record lock**: the system lock a program holds on part of the song file while it has the song open; on Linux it
  belongs to the program, and closing any handle of the file drops it (on macOS it depends on the SQLite that Qt uses).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a read-only open in the writer's program, the writer's shared lock is found by another program in 1
  of 1 checks on Linux and macOS (before and after, in the product's order).
- **SC-002**: On Linux, after another program closes the song, both helper files exist (2 of 2) and a third program reads
  the next save (1 of 1).
- **SC-003**: With today's order planted, the lock check fails on Linux.
- **SC-004**: The MG-2784 checks pass unchanged (3 of 3 tests).
- **SC-005**: `test_fault_disk_access` passes on Linux, Windows and macOS (0 false "saved").
- **SC-006**: The Inventory names every plain open of a song database; the source check finds 0 unlisted reads of a song
  file's first bytes.

## Assumptions

- Windows behaviour and outputs stay as they are; the new checks skip there with a stated reason.
- "This program has the song open" means a connection of the program's storage layer that is not closed; the storage
  layer keeps the list itself, by the song file's canonical path.
- The linux-ci and macOS runs prove the red/green on those systems; the local Windows build proves only that nothing
  changes there.
- The asset edge case of the archive (a person choosing the song file itself as an asset) and the project lock's own
  probe are named and left for later ids if wanted.
