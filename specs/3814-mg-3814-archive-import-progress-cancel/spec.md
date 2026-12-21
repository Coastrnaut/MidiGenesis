# Feature Specification: Archive import shows progress and can be cancelled (MG-3814)

**Feature Branch**: `feat/g-workspace-4` (group branch; spec folder `specs/3814-mg-3814-archive-import-progress-cancel`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3814 (split from MG-2255, source CAP-0614; extends passed MG-547 and MG-354 without reopening them).
AC-1: progress shown; cancel leaves no partial import. Test
`backlog.cap_0614.ac03_show_archive_import_progress_cancel` [fail: planted archive import where the step is skipped].

## Background

File > Import Portable Archive as New Workspace checks and unpacks a whole song with its history. With a large archive the
studio window stops answering until it ends: nothing says how far it is, and it cannot be stopped.

## Clarifications

### Session 2026-12-21

Autonomous run; reversible lead defaults.

- Q: Does the progress window open at once or after a delay? → A: At once, so that Cancel is there from the first moment;
  a small import closes it again quickly.
- Q: Can Cancel still work after the song folder has its name (the finishing step)? → A: Yes: the folder is the import's
  own until the import ends, so it is removed as it is today after a failure in that step.
- Q: Is a running check interrupted? → A: No. The window shows "Cancelling..." and the import stops at the next point of
  SC-004; no check is changed or split.
- Q: Which code and words does a cancelled import have? → A: `ws.import.cancelled`, "The import was cancelled. Nothing was
  created and the open song is unchanged."
- Q: Is the command-line restore changed? → A: No.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how far the import is (Priority: P1)

A musician imports a received archive and sees which step runs and how much is done, from start to end, while the studio
keeps answering.

**Why this priority**: First half of the acceptance.

**Independent Test**: `backlog.cap_0614.ac03_show_archive_import_progress_cancel`, first part.

**Acceptance Scenarios**:

1. **Given** an archive of a song with many versions, **When** it is imported, **Then** a progress window names each step
   in order and shows a percentage that never goes back and ends at 100%.
2. **Given** the import finished, **When** the result is shown, **Then** the new song folder opens with the same versions
   as the exported song.

### User Story 2 - Cancel without leftovers (Priority: P1)

A musician who chose the wrong archive presses Cancel (or Escape) at any step. The import stops, says that it was
cancelled, and nothing of it is left on the disk.

**Why this priority**: Second half of the acceptance.

**Independent Test**: Same test, second part: cancel once in every step.

**Acceptance Scenarios**:

1. **Given** the import is in any of its steps, **When** Cancel is chosen, **Then** the import stops, no new song folder and
   no temporary folder is left, and the archive is unchanged.
2. **Given** a cancelled import, **When** the same archive is imported again to the same folder name, **Then** it works.
3. **Given** a cancelled import, **When** the message is read, **Then** it says that the import was cancelled and that
   nothing was created, not that it failed.

### Edge Cases

- A damaged or hostile archive is refused as today with the same message; the progress window closes first.
- Cancel chosen when the import has just finished: the import counts as finished and is kept; the message says imported.
- One long check cannot be interrupted midway: the window says "Cancelling..." and the import stops when that check ends.
- A very small archive: the progress window may show only briefly.
- The folder for the new song did not exist before: a cancelled import also removes parent folders that it made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While an archive is imported the studio MUST show a progress window with the name of the current step and a
  percentage from 0 to 100 that never decreases.
- **FR-002**: The steps MUST be, in order: checking the archive, unpacking, checking the copy, reading every version,
  creating the song folder, finishing. Unpacking and reading versions MUST advance within the step.
- **FR-003**: The studio window MUST keep painting while an import runs; the open song cannot be edited meanwhile.
- **FR-004**: Cancel (button, Escape or the window's close button) MUST be offered during every step.
- **FR-005**: A cancelled import MUST leave no new song folder, no temporary folder or file and no parent folder that it
  made, and MUST not change the archive or the open song.
- **FR-006**: A cancelled import MUST be reported as cancelled with "nothing was created", under its own result code.
- **FR-007**: Every check of the import, the archive format and the result of an import that is not cancelled MUST stay as
  they are.
- **FR-008**: The progress window MUST have an accessible name, and its step and percentage MUST be text.

### Key Entities

- **Import progress**: current step, part of the step done, percentage of the whole.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the six steps are shown in order for a completed import, ending at 100%.
- **SC-002**: Cancelling in each of the six steps leaves 0 new files and folders beside the archive.
- **SC-003**: The import of an uncancelled archive gives the same versions as before the change.
- **SC-004**: Cancel takes effect at the next version, the next megabyte unpacked, or the end of the running check.

## Assumptions

- The command-line restore prints its result as today; a progress display there is not part of this feature.
- Exporting an archive and restoring a backup folder keep their present windows.
