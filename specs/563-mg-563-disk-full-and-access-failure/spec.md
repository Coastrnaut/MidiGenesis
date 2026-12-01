# Feature Specification: MG-563 Disk full and access failure

**Feature Branch**: `563-mg-563-disk-full-and-access-failure`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-563 Disk full and access failure: Inject IO, quota, locked DB and permission errors during autosave. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Saved indicator never false; recover and export path offered. Preserve existing functionality and approved Round 3 decisions."

Phase: Usability and fault-injection testing. Builds on MG-342 (manual edit autosave), MG-343 (periodic checkpoint),
MG-350 (disk failure handling and recovery copies), MG-353 (portable archive) and MG-337 (save status). This feature is a
fault-injection verification of the whole autosave path on real song files; it repairs any defect the injection finds.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (no owner blocker).

- Q: How does a retry decide that a save reported as failed was in fact stored? → A: It re-reads the branch head; when the head's music equals the pending music exactly, the earlier save is confirmed (indicator saved, naming that head) and nothing new is written; otherwise the existing stale-revision rule applies unchanged.
- Q: What stands in for a storage quota without filling the real disk? → A: The storage engine's own page limit set a few pages above the file's current size, so a series of edits succeeds until the limit and the next one fails with the engine's real "disk full" error.
- Q: Which real permission faults are applied, and to what? → A: The read-only attribute and an explicit Windows deny-write access-control entry for the current user on the song file, and a deny-create entry on the song's folder (the journal file cannot be created); only inside a test temporary folder, always removed afterwards.
- Q: Which "export path" must work while saving fails? → A: The existing portable archive export of the last saved version (verified on export), plus the MG-350 recovery copy of the shown music; both outside the song folder.
- Q: Where is the indicator checked? → A: On the Qt-free save badge that the studio displays (text, version, retry offer); the studio window is not opened by this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The save indicator never says "saved" when the change is not stored (Priority: P1)

A musician edits notes while the song file cannot be written: the disk is full, a storage quota is reached, another
program holds the file, the file or its folder is not writable, or the drive reports an I/O error. Whatever happens and
whenever it happens during the save, the save indicator shows "saved" only when the shown change really is in the song
file, as read back by an independent reader.

**Why this priority**: A false "saved" means silent data loss when the program is closed; it is the acceptance gate.

**Independent Test**: Inject each failure kind at every step of an autosave on a real song file and compare the
indicator with an independent read of the file after each step.

**Acceptance Scenarios**:

1. **Given** a song open with autosave, **When** a failure is injected before or after any step of the save, **Then**
   the indicator is "saved" only if the file's current version equals the indicator's version and holds the shown music;
   otherwise it shows a failure with a retry offer.
2. **Given** a failure reported after the file actually stored the change (uncertain outcome), **When** the musician
   retries, **Then** the indicator becomes "saved" naming the stored version and no duplicate version is created.
3. **Given** a failed save, **When** the failure is removed and the musician retries, **Then** the change is stored
   exactly once and the file passes its integrity check.

### User Story 2 - A way to keep the music is always offered (Priority: P1)

While saving fails, the musician is told what happened in plain words (no file paths), what is safe and what to do, and
can retry, save a recovery copy of the shown music in another folder, or export the last saved version as a portable
archive.

**Why this priority**: The acceptance names "recover and export path offered".

**Independent Test**: For every failure kind, the failure message and action are non-empty and path-free, a recovery copy
loads back equal to the shown music, and a portable archive of the last saved version can be exported and verified while
the failure is still shown.

**Acceptance Scenarios**:

1. **Given** a sticky save failure of any kind, **When** the musician asks for a recovery copy, **Then** a new project file
   in another folder loads back equal to the shown (unsaved) music.
2. **Given** a sticky save failure, **When** the musician exports a portable archive, **Then** the archive verifies and
   holds exactly the last saved version (it does not claim to hold the unsaved change).

### User Story 3 - Real access problems, not only simulated ones (Priority: P2)

Disk full, quota, lock and permission faults are produced for real where that is safe: the storage engine's own size
limit, a second real process holding the write lock, and real Windows access-control entries or read-only attributes
on files in a temporary folder. I/O errors are simulated through the existing test statement hook.

**Independent Test**: Each real fault produces a typed failure of the expected kind; nothing claims saved; after the fault
is removed (lock released, access restored, limit lifted) a retry stores the change.

### User Story 4 - Periodic checkpoints under the same faults (Priority: P3)

Draft and session checkpoints written every 10 seconds fail under the same faults without losing the draft, keep the
failure visible, pause paid work, and never turn the indicator to "saved".

### Edge Cases

- Failure after the commit step ran (the change is durable but reported failed).
- Quota reached part-way through a series of edits: earlier edits stay saved, the failing one is not claimed.
- Lock released while the failure is shown; access restored while the song is still open.
- The song file cannot be opened at all (read-only attribute, denied access): a typed refusal, nothing written.
- The folder refuses creation of the journal file.
- Export while another process holds the write lock.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every injected failure kind (disk full, quota, locked, permission denied, I/O) at every write step of
  an autosave, before or after the step, the save indicator MUST NOT be "saved" unless an independent read of the file
  shows the indicator's version as the current version holding the shown music.
- **FR-002**: A failure reported after the change was in fact stored MUST be resolved by the next retry as saved, naming
  the stored version, without creating another version and without discarding the shown music.
- **FR-003**: After the failure is removed, an explicit retry MUST store the pending change exactly once; the integrity
  check MUST be clean and committed history before the failure MUST be unchanged.
- **FR-004**: Every failure MUST be classified with a plain message and action that contain no file paths, and the
  indicator MUST offer retry.
- **FR-005**: While a save failure is shown, a recovery copy of the shown music in another folder and a portable archive
  export of the last saved version MUST both succeed (also while another process holds the write lock).
- **FR-006**: Disk-full and quota faults MUST be real storage-engine errors (engine size limit); the lock fault MUST be
  held by a separate real process; permission faults MUST use real file attributes or access-control entries in a
  temporary folder; I/O errors MAY be simulated and MUST be labelled simulated.
- **FR-007**: Checkpoint failures under the same faults MUST keep the draft unsaved-but-held, keep the failure visible,
  pause paid work and never make the indicator "saved".
- **FR-008**: Existing MG-342/343/350 behaviour (debounce, refusals, recovery copies, classification) MUST be unchanged.

### Key Entities

- **Save indicator state**: clean, pending, saving, saved (with version), failed (with classified error and retry offer).
- **Fault injection point**: failure kind, write step index, before/after phase.
- **Independent file reading**: current version, version count, event count, integrity problems, stored music.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 false "saved" indications across the full injection matrix (every kind x every step x both phases).
- **SC-002**: 100% of uncertain-outcome failures end "saved" after one retry with 0 duplicate versions.
- **SC-003**: 100% of failure kinds offer retry, a recovery copy that loads back equal, and a verifiable export.
- **SC-004**: 4 of 5 failure kinds produced by real faults; the remaining one labelled simulated in evidence.

## Assumptions

- No real disk is filled and no real drive is damaged; the engine's size limit stands in for disk full and quota.
- Windows access-control changes are made only on files and folders inside a test temporary folder and are always undone.
- The studio window is not exercised (another feature is changing the studio document files); the save indicator text
  and retry offer are the Qt-free badge the studio displays.
- Power loss and process kill are out of scope (MG-351, MG-558..562).

## Non-goals

- New user interface; network shares; physical hardware faults; automatic retries by a timer.
