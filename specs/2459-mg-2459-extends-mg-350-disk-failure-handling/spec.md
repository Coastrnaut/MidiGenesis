# Feature Specification: Storage faults during saves keep the last committed version visible, recoverable and lock-safe (extends MG-350)

**Feature Branch**: `feat/r7-g028-song` (no own branch; spec folder `specs/2459-mg-2459-extends-mg-350-disk-failure-handling`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2459, a rule-8 addition to the passed MG-350 (Disk failure handling), source R8-186, group R7-G028.
AC-1 (`backlog.r8_186.ac01`): after a write failure the session status shows the last committed revision; saving
resumes and export works once the disk is writable again; the writer queue and the per-project lock hold during the
fault. AC-2 (`backlog.r8_186.ac02`): the recovery copy holds the unsaved notes themselves, and no failure text shown to
the person contains a raw path. AC-3 (`backlog.r8_186.ac03`): after the process is terminated in the middle of a save,
reopening reports the newest change as unresolved while the prior committed content stays retrievable. Each test must
fail with the planted fault "MG-350 behaviour reverted to its passed state".

## Clarifications

### Session 2026-12-22

- Q: What exactly does "unresolved" mean when the song is reopened after a save was cut off? → A: The recovery scan
  says the session needs recovery (condition dirty, not clean), the latest checkpoint still holds the draft of the
  change and that draft differs from the stored head, and the save status of the reopened song is not "Saved" for it.
- Q: How is "a second writer of the same project" made? → A: A second attempt to take the per-project lock on the same
  project folder while the first session holds it; it must report the lock as held by another and write nothing.
- Q: What counts as a raw path in a person-facing text? → A: Any drive letter followed by a colon and a slash or
  backslash, any word with a slash or backslash between two names of two or more characters ("I/O" is not a path), the test's temporary folder, and any project or
  storage file name (".sqlite", ".mgproj"). The tests feed store errors whose own messages contain such paths.
- Q: What is the export in AC-1? → A: Writing the stored song after the successful retry as a project file in another
  folder; it must load back as the edited music.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person sees the safe version and can carry on once the disk is writable (Priority: P1)

A person edits a song while the disk is full. The save fails. The song's status names the last version that really is
stored, never the failed change. Billable work stays paused. When space is freed, one retry stores the change once, and
an export of the song works. During the fault nobody else can write the same song: a second writer of the same project
is refused, and saves queued behind the failed one run one at a time.

**Why this priority**: a status that claims or hides the wrong version makes the person trust work that is not stored.

**Independent Test**: `backlog.r8_186.ac01`.

**Acceptance Scenarios**:

1. **Given** a stored song at version V and a disk-full fault from the storage engine, **When** an edit is saved,
   **Then** the save status is "Save failed", the status names V as the last saved (safe) version, retry is offered,
   billable work is paused, and the stored head, version count and integrity are unchanged.
2. **Given** that failure, **When** the fault is removed and the person retries, **Then** exactly one new version is
   stored, the status is "Saved" naming the new version, billable work is no longer paused, and an export of the song
   written afterwards loads back as the edited music.
3. **Given** the song open in one session with the fault active, **When** a second session tries to take the same
   project's lock, **Then** it is refused with a typed error and writes nothing; the first session's lock still holds.
4. **Given** several saves submitted to the song's writer queue while the fault is active, **When** they run, **Then**
   they run one at a time in submission order (no two overlap), the failing ones change nothing, and the stored head
   only ever moves to a version produced by a save that succeeded.

---

### User Story 2 - The recovery copy holds the unsaved notes, and no text shows a path (Priority: P1)

While saving fails, the person writes a recovery copy. The copy holds exactly the notes on screen, including the ones
not stored yet. Every text shown about the fault (the fault message and action, the header status text, its tooltip
and accessible name) gives no folder or file path.

**Why this priority**: a recovery copy that only exists as a file does not save the person's work; a path in a message
leaks the person's folders and user name.

**Independent Test**: `backlog.r8_186.ac02`.

**Acceptance Scenarios**:

1. **Given** a failed save of an edit that adds notes, **When** a recovery copy is written to another folder, **Then**
   the copy loads back and its notes (pitch, start, length, velocity per track) equal the unsaved music, including every
   added note, and differ from the stored head.
2. **Given** every fault kind (disk full, permission denied, locked, I/O, corrupt, other), including store errors whose
   own message contains a path, **When** the fault is described for the person, **Then** the message and action contain
   no path (no drive letter, no folder separator sequence, no temp folder, no project file name).
3. **Given** the header built from the failed save, **When** its text, tooltip and accessible name are read, **Then**
   none contains a path.

---

### User Story 3 - A save cut off by process termination stays unresolved, not lost (Priority: P2)

The program is terminated in the middle of a save, after the draft of the change was checkpointed and before the
version was committed. On reopen the newest change is reported as unresolved: it is not shown as saved and not dropped.
The last committed version opens and reads back exactly.

**Why this priority**: termination mid-save is rare but the outcome must be honest.

**Independent Test**: `backlog.r8_186.ac03`.

**Acceptance Scenarios**:

1. **Given** a child process killed inside the commit of a save, **When** the song is reopened, **Then** the stored head
   is the version before the save, its music reads back exactly, and the integrity check is clean.
2. **Given** that reopen, **When** the recovery scan runs, **Then** the session is reported as needing recovery (not
   clean), the newest change is listed as unresolved with its draft still retrievable, and the save status is not
   "Saved" for that change.

### Edge Cases

- A store error message that itself carries a path is never passed through to the person.
- A retry while the fault is still active fails again and changes nothing.
- A second writer is refused even while the first session's save is failing.
- Termination before any draft was checkpointed leaves nothing to report as unresolved; the scan then says clean or
  interrupted with no invented change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a failed save the session status MUST name the last committed version as the safe version and MUST
  NOT show "Saved" for the failed change.
- **FR-002**: Once the fault is removed, one explicit retry MUST store the change exactly once and an export MUST work.
- **FR-003**: During a fault, a second writer of the same project MUST be refused by the per-project lock, and the
  writer queue MUST run saves one at a time in submission order.
- **FR-004**: A recovery copy written while saving fails MUST contain the unsaved notes exactly.
- **FR-005**: No person-facing fault text (fault message, action, header text, tooltip, accessible name) MUST contain a
  raw path, also when the underlying store error message contains one.
- **FR-006**: After termination mid-save, reopening MUST keep the prior committed content retrievable and MUST report
  the newest change as unresolved, never as saved and never silently dropped.
- **FR-007**: Billable work MUST stay paused while saving fails; atomic commits, stale-revision refusal and lock checks
  MUST hold.
- **FR-008**: Existing workspaces, the schema and goldens MUST stay byte-identical.
- **FR-009**: Each acceptance test MUST fail when the residual is reverted to MG-350's passed behaviour (planted fault).

### Key Entities

- **Safe version**: the last version that is committed in storage, named while a change is unsaved or failed.
- **Fault description**: the fault kind with a plain message and action, shown to the person.
- **Recovery copy**: a new project file in another folder that holds the music shown in the editor.
- **Unresolved change**: a change whose draft exists but whose save never committed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 4 of 4 fault scenarios of story 1 the status names the safe version and the stored song is unchanged.
- **SC-002**: The recovery copy matches the unsaved music on 100% of notes.
- **SC-003**: 0 paths in the texts of 6 of 6 fault kinds and in the header texts.
- **SC-004**: After termination mid-save, 1 of 1 reopen shows the prior version intact and the change unresolved.
- **SC-005**: 0 changed bytes in existing goldens, fixtures and the schema.

## Assumptions

- Faults come from the existing fault oracle only: the engine's page limit (disk full), a second connection holding the
  write lock, a read-only file, and the test statement hook (I/O). No real disk is filled or damaged; all files live in
  temporary folders.
- "Export" means writing the stored song as a project file in another folder after the retry (see Clarifications).
- Termination is a real child process killed by the test while it waits inside the commit.
- The tests run offline; no provider is contacted and nothing is spent.
- MG-350 (pass) is the only predecessor.
