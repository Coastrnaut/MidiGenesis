# Feature Specification: MG-350 Disk failure handling

**Feature Branch**: `worktree-agent-a9d39b3f4f9744adb` (spec directory `350-mg-350-disk-failure-handling`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-350 Disk failure handling: Inject disk full, permission denied, locked file and IO errors. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Never mark failed commit saved; preserve last valid revision and offer recovery location. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 items 4-5 ("Save failures are sticky and actionable, pause further paid
requests when critical persistence is unavailable"; "handle busy, disk full, permissions, corruption"). Builds on
MG-335 (health guard, sticky store errors), MG-337 (save tracker: saved only with the stored head), MG-342 (autosave,
explicit retry) and MG-347..349 (backups).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: How is each fault injected in tests? → A: Disk full: a real engine size limit on the connection (maximum page
  count set to the current size), so the engine itself reports "full"; locked: a second real connection holds the write
  lock and the store's busy timeout expires; permission denied: the database file's read-only attribute is set before
  opening, so writes are refused by the engine/OS; I/O error: simulated at the commit statement (labelled simulated).
- Q: What does "preserve last valid revision" measure? → A: Stored head id and envelope hash, version count and event
  count equal before and after the failed commit; integrity check clean; reopening from a new connection shows the
  same head.
- Q: Where is the recovery copy suggested? → A: The person's Documents folder (`MidiGenesis Recovery` inside it),
  never the song folder; the person may choose any other folder.
- Q: Does a recovery copy change the workspace? → A: No: it is an export of the music shown in the editor; the
  workspace, its save status and its pending change are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed save never looks saved (Priority: P1)

When the disk is full, the song file is not writable, another program locks it, or the drive reports an I/O error,
the studio shows the save as failed with a plain reason and what to do, keeps the last stored version intact, and
keeps the unsaved change in memory. Paid AI requests pause until a save works again.

**Why this priority**: Showing "saved" for work that is not on disk is the worst durability failure.

**Independent Test**: For each fault (disk full, permission denied, locked, I/O error) make a commit fail; check the
save status is "failed" (never "saved"), the stored head and every stored version are unchanged, the database passes
its integrity check, paid work is paused, and the change is still in the editor.

**Acceptance Scenarios**:

1. **Given** each injected fault, **When** an edit is saved, **Then** the save status says failed with the fault's
   plain reason and the last valid version is the stored head.
2. **Given** the fault is removed, **When** the person retries, **Then** the change is stored once and the status says
   saved with the new version.

---

### User Story 2 - I can put my unsaved work somewhere safe (Priority: P1)

While saving fails, the studio offers "Save Recovery Copy...": the current music (including the unsaved change) is
written as a new project file to a folder the person chooses (default suggestion: the person's Documents folder, not
the failing song folder). Nothing existing is overwritten.

**Independent Test**: With saving failing, write a recovery copy to another folder; it loads and equals the current
music; a second copy gets a new name.

**Acceptance Scenarios**:

1. **Given** a failing save, **When** a recovery copy is written to another folder, **Then** a new file exists that
   loads to the same music, and the workspace is unchanged.
2. **Given** the chosen folder already has a recovery copy from the same second, **When** another is written, **Then**
   it gets a different name.

### Edge Cases

- The recovery folder is also not writable: a plain error; nothing else changes.
- The fault disappears by itself: nothing is saved until the person retries (no automatic retry loop).
- A backup (MG-347) fails because of the same fault: shown in the backup status (MG-348), not as a save failure.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every store failure MUST be classified into disk full, permission denied, locked/busy, I/O error,
  corrupt or other, each with a plain message and a suggested action.
- **FR-002**: A failed commit MUST leave the save status failed (sticky) and never saved; the stored head, versions
  and events MUST be unchanged; paid work MUST be paused (critical persistence unavailable).
- **FR-003**: After a failure the database MUST still pass its integrity check and reopen at the last valid version.
- **FR-004**: The studio MUST offer Edit > Save Recovery Copy... while a save failure is unresolved (and at any time
  from the menu), writing the current music to a new `.mgproj` file named `<title>-recovery-<UTC stamp>.mgproj` in a
  chosen folder; existing files are never overwritten.
- **FR-005**: The suggested recovery folder MUST NOT be the song workspace folder.
- **FR-006**: The save badge tooltip MUST name the reason and the two actions (retry, recovery copy).
- **FR-007**: Real fault injection is used where the platform allows it (engine size limit for disk full, a second
  connection holding the write lock, a read-only file attribute); I/O errors are simulated at the statement level and
  labelled simulated.
- **FR-008**: Fault handling and recovery copies use local files only; no network access.

### Key Entities

- **DiskFault**: kind, plain message, action.
- **RecoveryCopy**: folder, file name, written music.

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of injected fault cases the status is never "saved" for the failed change and the stored head is
  the previous version.
- **SC-002**: 100% of recovery copies load back equal to the music shown when they were written.
- **SC-003**: 0 existing files overwritten by recovery copies.

## Assumptions

- Recovery copies use the existing project file format (`.mgproj`), which opens in any MidiGenesis version.
- Free-space probing before writes stays MG-335's responsibility.

## Non-goals

- Automatic retry loops, moving the workspace, repairing a corrupt database (restore from backup is MG-349).
