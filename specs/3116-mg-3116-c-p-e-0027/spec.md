# Feature Specification: MG-3116 Restore a backup, edit one copy: the library list shows each copy's counts

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full review c P-E-0027 (e5-c-destinations.tsv:16): "Restore a backup, edit one copy: library list shows
per-location counts"; oracle: pass when this holds; planted run where it does not (test must reject).

## Context

A restore makes a new song folder holding the same song identity as the original (MG-349: the backup's workspace
record is copied). After the musician edits one of the two, the two folders differ: the edited one has more versions.
The library (MG-334) then finds one identity at two places and lists it as "in several places"; MG-2214 keeps each
place's own facts. This feature proves that whole journey end to end, through the commands the musician uses, and that
the list shows the right count beside each place, not the newest copy's count twice.

## Clarifications

### Session 2026-12-22

- Q: How is the one-copy edit made in the test? → A: through the workspace service, one commit on main (as the
  backup test's song maker does); backup, restore, rebuild and list go through `midigenesis_ws`.
- Q: Which copy is edited? → A: the original in AC-1; a second run edits the restored copy (edge case), so the counts
  are shown to follow the folder.
- Q: What does the planted case change? → A: it rewrites each place's facts in the JSON list to the newest copy's
  counts, the MG-2214 planted fault; the test's comparison with each folder's own counts must fail it.
- Q (research, 2026-12-25): Does the edited copy differ in branches too? → A: yes, it also gets a second branch, so the
  places read 4 versions, 2 branches and 3 versions, 1 branch. A second planted case gives every place the newest copy's
  branch count with the versions right, and must fail as well.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two copies of one song show their own counts (Priority: P1)

A musician backs up a song, restores the backup into a second folder, adds a version to one copy only, and rebuilds and
lists the library.

**Why this priority**: it is the whole feature; a wrong count could make the musician delete the copy holding more work.

**Independent Test**: backlog.mg3116.ac01 (the original edited) and backlog.mg3116.ac02 (the restored copy edited) run
the journey on temporary folders and read the list's text and JSON.

**Acceptance Scenarios**:

1. **Given** a song with 3 versions, a backup and a restore of it into a second folder, **When** one copy gets one more
   version and the library is rebuilt over both folders and listed, **Then** the song is listed once as in several
   places, with the edited copy showing 4 versions and the other 3, in the text list and in the JSON list.
2. **Given** the same journey, **When** the counts are read, **Then** each place's counts equal what that folder alone
   reports through `midigenesis_ws history`/`info`, and the place names are the two folders.
3. **Given** a planted list that shows the newest copy's counts at every place, **When** the test reads it, **Then** the
   test reports a failure.

### Edge Cases

- No edit after the restore: both places show the same counts (3 and 3); still listed as in several places.
- The edited copy is the restored one rather than the original: the counts follow the folder, not which came first.
- One copy deleted after the rebuild: out of scope (MG-334 missing/moved rules, unchanged).
- Library files written before MG-2214 (no per-place facts): unchanged old route, the place names only (MG-2214's test).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a backup, a restore into another folder and an edit of one copy, a library rebuild over both folders
  MUST list the song once, as in several places, naming exactly the two song folders (the backup kept inside the
  original's folder is not a place).
- **FR-002**: Each place MUST show its own version and branch counts, in the text list and in the JSON list.
- **FR-003**: Each place's counts MUST equal the counts that folder reports on its own.
- **FR-004**: The journey MUST use the musician's commands `backup`, `restore`, `library rebuild` and `library list`,
  with the one edit made as one commit on main through the workspace service, offline, with no provider call, on
  temporary folders.
- **FR-005**: The test MUST include a planted case (newest copy's counts at every place) and fail it.
- **FR-006**: Nothing stored changes: library files, backups and song folders made before this feature read as before.

### Key Entities

- **Place** (location): one folder holding the song identity, with its version and branch counts.

## Success Criteria *(mandatory)*

- **SC-001**: In the journey, the two places show 4 versions, 2 branches and 3 versions, 1 branch, matching each folder: 2 of
  2 places right.
- **SC-002**: The planted cases are caught: 2 of 2.
- **SC-003**: The existing MG-2214, MG-334 and backup/restore tests pass unchanged.

## Assumptions

- A restore keeps the song identity (MG-349 copies the workspace record; restore.h); this is what makes the two folders
  one song with two places.
- The edit is one commit on main through the workspace service (Clarifications).
- If the journey shows a product defect (for example the list printing the newest copy's count), the fix is part of
  this feature and stays inside the library list's printing; no stored format changes.
- No metric rows; no GUI change (the studio library view is a split for the studio window slot if wanted).
