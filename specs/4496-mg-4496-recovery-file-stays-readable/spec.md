# Feature Specification: The recovery file of an unsaved song stays readable

**Feature Branch**: `feat/mg-4496-4498-audit`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4496: "The recovery file of an unsaved song stays readable (MG-122, MG-020): the 60 s autosave appends a whole song each time, also unchanged; past 256 MiB nothing is offered after a crash and nothing is said."

## The fault in this version

A classic song that has not been saved is written whole to the recovery file every 60 seconds, also when nothing changed. A file above 256 MiB is refused as a whole. Research measured the border: just over 256 MiB refused, just
under restored; it is reached after about 29 hours of unsaved work with 4,211 notes, or about 99 hours with 1,223 notes. After a crash the studio then offers nothing and says nothing. It goes on writing into the unreadable file,
and a normal close deletes that file. (The size border was run; the silence and the deletion were read in the code.)

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default; all are reversible.

- Q: At which size is the file cut? → A: 64 MiB, a quarter of the reading limit (FR-002).
- Q: How many songs stay? → A: Two. If the end is torn later, a whole song is still there (FR-002).
- Q: Does a file that gives no song open a question at the start? → A: No, a line in the status bar; there is nothing to choose (FR-006).
- Q: Is a file kept that holds only a torn first record? → A: Yes. The program can't know its worth; the line says that the person can delete it (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The newest song comes back, however long I worked (Priority: P1)

A person works for days without saving, and the computer stops. At the next start the studio offers the song as it was at the last autosave.

**Why this priority**: it is the only copy of the work.

**Independent Test**: a recovery file above 256 MiB with a whole song at its end.

**Acceptance Scenarios**:

1. **Given** a recovery file above 256 MiB that ends with a whole song, **When** it is read, **Then** that song is returned.
2. **Given** a recovery file above 64 MiB, **When** the next autosave is written, **Then** the file holds the newest earlier song and the new one, and nothing else.
3. **Given** the file of scenario 2 with a torn end, **Then** the earlier of the two songs is returned.
4. **Given** the file can't be replaced at that moment, **When** the autosave is written, **Then** the new song is added to it all the same.

### User Story 2 - An unchanged song isn't written again (Priority: P2)

A person leaves the studio open with unsaved work and goes away. The recovery file doesn't grow.

**Why this priority**: it removes most of the growth.

**Independent Test**: save the same song twice and compare the file.

**Acceptance Scenarios**:

1. **Given** the last saved song, **When** the same song is saved again, **Then** the file is unchanged and the save counts as done.
2. **Given** another song was saved in between, or the end of the file is torn, **When** the first song is saved again, **Then** it is written.

### User Story 3 - An unreadable recovery file is named and kept (Priority: P2)

A person starts the studio after a crash and the recovery file gives no song. The status bar names the file and the reason. The file stays as it is.

**Why this priority**: today the studio is silent and later deletes the file.

**Independent Test**: a damaged file, a start, new work, a normal close.

**Acceptance Scenarios**:

1. **Given** a recovery file that isn't empty and gives no song, **When** the studio starts, **Then** the status bar names the file, the reason, and that the file is kept.
2. **Given** scenario 1, **When** the person works on and closes normally, **Then** the file is unchanged, byte for byte.

### Edge Cases

- No whole song in a file above 64 MiB: nothing is thrown away; the new song is added.
- A song that alone is above 256 MiB can't be read back: the autosave fails and the existing notice says so.
- A recovery file above 256 MiB that is imported into a song folder gives its newest song too.
- Two studio windows with the same file: at the moment of cutting, a song that the other window writes in that instant can be lost. Its next autosave writes it again (checked 2026-12-28: the other window autosaves every 60 s while it has unsaved changes, and FR-005 compares with the end of the file, which is then this window's song, so it writes; on Windows the replacement fails while the other window holds the file open, and the song is added instead, FR-004). Recovery only ever gives the newest whole song, so the cut takes away nothing it could have given, except in that instant; a stop of the other window before its next autosave loses its newest snapshot, as any stop between two autosaves does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading MUST return the newest whole song within the last 256 MiB of the file, whatever the size of the file.
- **FR-002**: A save that would leave the file above 64 MiB MUST replace it by the newest whole earlier song and the new one.
- **FR-003**: That replacement MUST happen in one step, so that a stop at any moment leaves the old file or the new one whole.
- **FR-004**: If the file can't be replaced, or holds no whole song, the new song MUST be added to it, and nothing removed.
- **FR-005**: A song equal to the last record of the file MUST NOT be written again.
- **FR-006**: At its start the studio MUST name a recovery file that gives no song, with the reason, and MUST NOT write to it or delete it.
- **FR-007**: A song too large to be read back MUST be refused with an error, and the file MUST stay as it was.
- **FR-008**: The form of the records and the rule for damaged records MUST stay as they are.

### Key Entities

- **Recovery file**: whole songs one after another, each with its length and check sum. The last whole one counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A file of 257 MiB gives its newest song (before: none).
- **SC-002**: After each save the file is at most 64 MiB, or holds two songs only, unless FR-004 applies.
- **SC-003**: 0 bytes are written for an unchanged song.
- **SC-004**: 0 recovery files that give no song are deleted by a normal close.

## Assumptions

- Song folders don't use this file.
- The autosave stays every 60 seconds.
