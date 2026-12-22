# Feature Specification: Close compaction removes the journal helper files, and read-only opening falls back cleanly (extends MG-344)

**Feature Branch**: `feat/r7-g028-song` (no own branch; spec folder `specs/2784-mg-2784-extends-mg-344-checkpoint-compaction`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2784, a rule-8 addition to the passed MG-344 (Checkpoint compaction), source R8-511, group R7-G028. AC-1 and
AC-2: "Checkpoint and remove -wal/-shm on close; fall back to read-only open" (source docs/lab/macos.md:2088: some
storage engines keep an empty journal file and its index file after the last close, and cannot open a write-ahead song
read-only when those helper files are missing). Tests `backlog.r8_511.ac01` and `backlog.r8_511.ac02`, each failing when
MG-344 behaviour is reverted.

## Clarifications

### Session 2026-12-22

- Q: How does the close compaction know it is the only connection to the song? → A: It asks the storage engine for
  exclusive use by switching the song out of write-ahead logging; the engine allows that only when no other connection
  is open. If the engine refuses, the outcome is "deferred" and nothing is changed.
- Q: In what state is the song file after a close compaction? → A: It uses the ordinary rollback journal, which needs no
  helper files while closed; the next writable open switches it back to write-ahead logging as every writable open does
  today. No record changes in either step.
- Q: What kind of read-only open is the fallback? → A: An open that treats the song file as unchangeable for the length of
  the open (no locks, no helper files). It is used only when the normal read-only open failed because the helper files
  are missing, which means no writer is active.
- Q: Who shows the report to the person? → A: The caller of the close compaction (the studio or a command); this
  feature returns the report and its sentence and proves both, but does not change the studio window.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Closing a song tidies its folder without touching its history (Priority: P1)

The person closes a song. On that explicit close request the program folds the journal into the song file and removes
the two journal helper files, so the song folder holds only the song file. The person is told what happened in one
plain sentence. Every version, checkpoint and event of the song is still there afterwards. When another window or
program still has the song open, nothing is changed and the person is told the tidy-up waits until the song is closed
everywhere.

**Why this priority**: helper files left behind make a song folder look damaged, break copying the folder to another
machine and are the cause of the read-only failures seen on one platform.

**Independent Test**: `backlog.r8_511.ac01`.

**Acceptance Scenarios**:

1. **Given** a song with several stored versions, checkpoints and a journal that holds data, open in one connection only,
   **When** the close compaction runs, **Then** the report says it was done, the journal helper files no longer exist,
   and a fresh open shows the same head, the same number of versions, checkpoints and events and a clean integrity
   check.
2. **Given** the same song also open in a second connection, **When** the close compaction runs on the first,
   **Then** the report says it was deferred because the song is open elsewhere, nothing in the song is changed, and the
   second connection still reads the same head.
3. **Given** any report, **When** its text is read, **Then** it is one plain sentence with no file or folder path.
4. **Given** a song closed without the close compaction (the existing close), **When** it is reopened, **Then** the stored
   song is unchanged and works as before (the compaction never runs on its own).

---

### User Story 2 - A song opens read-only even without its helper files (Priority: P1)

A second window, a checker or a backup tool opens the song read-only. After a close compaction this works with no
helper files present. When a read-only open of a write-ahead song fails only because its helper files are missing, the
program opens it read-only in a mode that needs no helper files, says so in one plain sentence, writes nothing and
refuses every change.

**Why this priority**: a read-only opener that fails shows the person an empty or broken song although the file is fine.

**Independent Test**: `backlog.r8_511.ac02`.

**Acceptance Scenarios**:

1. **Given** a song after a close compaction, **When** it is opened read-only, **Then** it opens, reads the same head and
   music, and no helper file is created.
2. **Given** a read-only open of a write-ahead song whose helper-file failure is simulated, **When** the open runs,
   **Then** it succeeds through the fallback, reports the fallback plainly (no path), reads the same head and music,
   refuses a write with the read-only error, and the song file bytes are unchanged.
3. **Given** a writable open, **When** the same failure is simulated, **Then** no fallback is used (a writable opener never
   silently becomes read-only) and the existing error is returned.

### Edge Cases

- A close compaction requested on a read-only store does nothing and says so.
- A close compaction requested while a transaction is open is refused with the existing busy error and changes nothing.
- A song in the rollback-journal fallback mode (no write-ahead log) has no helper files: the compaction reports done
  with nothing to remove.
- The next writable open after a compaction returns the song to write-ahead logging, as every writable open does today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An explicit close compaction MUST fold the journal into the song file and remove the journal helper files
  when it is the only connection to the song.
- **FR-002**: When another connection is open, the close compaction MUST change nothing in the song and MUST report that
  it was deferred.
- **FR-003**: The close compaction MUST NOT delete or change any version, checkpoint, event or other stored record;
  head, counts and integrity are equal before and after.
- **FR-004**: The close compaction MUST only run on an explicit request and MUST return a report with one plain
  sentence (no path) for the caller to show the person.
- **FR-005**: After a close compaction a read-only open MUST succeed without helper files and read the same head.
- **FR-006**: When a read-only open of a write-ahead song fails because its helper files are missing, the store MUST
  fall back to a read-only open that needs no helper files, report the fallback plainly, write nothing and refuse every
  write. A writable open MUST NOT fall back.
- **FR-007**: Songs closed the existing way, and all goldens, fixtures and the schema, MUST stay byte-identical.
- **FR-008**: Each acceptance test MUST fail when the residual is reverted to MG-344's passed behaviour.

### Key Entities

- **Journal helper files**: the write-ahead journal file and its index file next to the song file.
- **Close compaction report**: outcome (done, deferred, not applicable), whether helper files were removed, the number
  of journal pages folded in, and one plain sentence.
- **Read-only fallback**: a read-only open that treats the file as unchangeable and needs no helper files, marked so in the
  store's diagnostics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a close compaction on a sole connection, 0 helper files remain and 100% of records are unchanged.
- **SC-002**: With a second connection open, 0 changes and a "deferred" report in 1 of 1 runs.
- **SC-003**: A read-only open succeeds in 2 of 2 cases (after compaction; through the fallback) with the same head.
- **SC-004**: 0 paths in report and fallback texts; 0 changed bytes in existing goldens, fixtures and the schema.

## Assumptions

- The helper-file failure is platform specific (it does not happen with the engine used on Windows), so it is simulated
  through a test-only option of the store.
- The close compaction is offered as an explicit call that returns its report; showing it in the studio's close flow is
  the caller's job (studio window code is out of this feature's scope).
- Offline; no provider; temporary folders only. MG-344 (pass) is the only predecessor.
