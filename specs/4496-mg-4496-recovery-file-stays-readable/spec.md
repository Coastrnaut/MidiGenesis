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
- Q: Is a file kept that holds only a torn first record? → A: Yes. The program can't know its worth; the line says that the person can delete it (FR-006). It is moved aside under a new name, so until it is deleted, later crashes are still offered (ruling 510).

### Session 2026-12-28 (outside reading of gate 15, ruling 510)

- Q: A kept unreadable file made every later session write beside it, where no start looks, so a later crash was never offered (R1). What is done? → A: The unreadable file is moved aside under a new name that no file has, its bytes unchanged, and named in the status line; the studio goes on with the usual recovery file (FR-006, US3 scenario 3).
- Q: A song within 256 MiB with more elements than a project file may hold (12,000,000) was written and then couldn't be read back (R2). What is done? → A: It is refused and named like a song above 256 MiB, before any cut, so the earlier readable song stays (FR-007).
- Q: A file that another program holds at the start was "can't be read" (R3). What is done? → A: Reading the end of the file waits for it, as saving does (FR-009). The rest of R3 is in the edge cases.

### Session 2026-12-28 (second outside reading of gate 15, ruling 511)

- Q: A good file that another program only holds longer than the window's wait was passed over silently or moved aside (F1). What is done? → A: The start reads each file once and keeps the result. A file that can't be opened or read at that moment is never moved: it is kept, named, and offered at the next start that can read it. Only a file that gives no song for another reason (empty, not JSON, not a song) is moved aside (FR-006, US3 scenario 4).
- Q: The window that writes beside a kept file wrote where no start looked, the same loss as R1 (ruling 511). What is done? → A: The start also looks at every recovery file beside the usual one that no running window uses, and offers the newest readable song; the others stay and are named (FR-010, US3 scenario 5).
- Q: The file is gone when the move is tried, because another window moved it first (N1)? → A: Nothing is said; the window goes on with the usual file.
- Q: Can the move replace a file that took the new name in between (N2)? → A: No. The move refuses a name that is taken, in one step where the system offers one.
- Q: A recovery file written by a newer version (N3)? → A: It stays where it is and is named; it is not moved, so the newer version still offers it.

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
5. **Given** a song whose record is larger than the reading limit, or that the limits of a project file can't read back, **When** the autosave is written, **Then** it fails with a message and the file is unchanged.
6. **Given** a recovery file above 256 MiB that another program holds for a moment, **When** it is read, **Then** the studio waits for it and returns the newest song.
7. **Given** a recovery file written by an earlier version, with a damaged record in it, **When** it is read, **Then** its newest whole song is returned as before.

### User Story 2 - An unchanged song isn't written again (Priority: P2)

A person leaves the studio open with unsaved work and goes away. The recovery file doesn't grow.

**Why this priority**: it removes most of the growth.

**Independent Test**: save the same song twice and compare the file.

**Acceptance Scenarios**:

1. **Given** the last saved song, **When** the same song is saved again, **Then** the file is unchanged and the save counts as done.
2. **Given** another song was saved in between, or the end of the file is torn, **When** the first song is saved again, **Then** it is written.

### User Story 3 - An unreadable recovery file is named and kept (Priority: P2)

A person starts the studio after a crash and the recovery file gives no song. The status bar names the file and the reason. The file is moved aside under a new name, unchanged, and a later crash is still offered.

**Why this priority**: today the studio is silent and later deletes the file.

**Independent Test**: a damaged file, a start, new work, a normal close; and a damaged file, a start, new work, a crash, the next start.

**Acceptance Scenarios**:

1. **Given** a recovery file that isn't empty and gives no song, **When** the studio starts, **Then** the status bar names the file, the reason, the name it was moved to, and that the file is kept.
2. **Given** scenario 1, **When** the person works on and closes normally, **Then** the moved file is unchanged, byte for byte.
3. **Given** scenario 1, **When** the person works on and the computer stops, **Then** the next start offers that work.
4. **Given** a recovery file with a whole song that another program holds longer than the wait, **When** the studio starts, **Then** the file stays under its name, unchanged, the status bar says that it can't be opened now, and the next start offers the song.
5. **Given** a recovery file that is kept where it is (it can't be moved, can't be opened now, or was written by a newer version) and a window that wrote its work beside it, **When** the computer stops and the studio starts again, **Then** that work is offered, unless a running window still uses its file; the kept file stays unchanged and is named.
6. **Given** two recovery files with songs that no running window uses, **When** the studio starts, **Then** the one written last is offered, the other stays unchanged and is named, and after Discard the next start offers the other.

### Edge Cases

- No whole song in a file above 64 MiB: nothing is thrown away; the new song is added.
- A song that alone is above 256 MiB, or has more elements than a project file may hold, can't be read back: the autosave fails and the existing notice says so; the file keeps the earlier song.
- A file of an earlier version whose newest song alone is above 256 MiB gives no song; it is named and moved aside (FR-006).
- The unreadable file can't be moved (another program holds it longer than the wait, or the folder refuses it): it is kept where it is, the status line says so, and this window writes beside it. A later crash of that window is offered at the next start (FR-010).
- A good file that another program holds longer than the wait (0.25 s in the window), or that this user may not read: it is not moved and the status line says that it can't be opened now; the next start tries it again (FR-006).
- The file is gone when the move is tried (another window moved it first): nothing is said, and the window goes on with the usual file.
- A file written by a newer version stays where it is and is named (FR-006).
- Several files beside the usual one hold songs: the one written last (the time of the file) is offered and the others stay and are named (FR-010).
- A file beside the usual one that a running window writes is not offered while it runs. The usual file is offered even then, as before. That a second start offers the usual file of a running window is MG-5305, not this feature.
- Two studios that start together never take the same file beside the usual one.
- Another window writes its first autosave in the very instant of this start, and this window sees a torn record: it is moved aside. The other window's next autosave writes into the usual file again (FR-005 compares with the end of the file).
- A cut stopped by a crash may leave a temporary file beside the recovery file, up to the size of two songs. It is not read.
- The status line at the start can be replaced by a later status message; the moved file stays where the line said.
- For a song above 64 MiB every save cuts. That holds up to about four copies of the song's text in memory at once (the file read, the newest record, the new record and the joined text).
- A recovery file above 256 MiB that is imported into a song folder gives its newest song too.
- Two studio windows with the same file: at the moment of cutting, a song that the other window writes in that instant can be lost. Its next autosave writes it again (checked 2026-12-28: the other window autosaves every 60 s while it has unsaved changes, and FR-005 compares with the end of the file, which is then this window's song, so it writes; on Windows the replacement fails in the instant of the other window's own write, and the song is added instead, FR-004; on Linux and macOS the replacement goes ahead, and that write lands in the replaced file without an error; its next autosave writes again). Recovery only ever gives the newest whole song, so the cut takes away nothing it could have given, except in that instant; a stop of the other window before its next autosave loses its newest snapshot, as any stop between two autosaves does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading MUST return the newest whole song within the last 256 MiB of the file, whatever the size of the file.
- **FR-002**: A save that would leave the file above 64 MiB MUST replace it by the newest whole earlier song and the new one.
- **FR-003**: That replacement MUST happen in one step, so that a stop at any moment leaves the old file or the new one whole.
- **FR-004**: If the file can't be replaced, or holds no whole song, the new song MUST be added to it, and nothing removed.
- **FR-005**: A song equal to the last record of the file MUST NOT be written again.
- **FR-006**: At its start the studio MUST name a recovery file that gives no song, with the reason, and MUST move it aside under a new name that no file has, with its bytes unchanged, so that later autosaves and a later crash use the usual file. It MUST NOT change or delete it. If it can't be moved, it MUST be kept where it is and the window writes beside it. A file that can't be opened or read at that moment (another program has it open, or the right is missing) MUST NOT be moved: it is kept where it is, named, and offered at the next start that can read it. A file written by a newer version MUST NOT be moved either; it is kept and named. Each file is read once at the start.
- **FR-007**: A song whose record is larger than 256 MiB, or that the limits of a project file can't read back (12,000,000 elements), MUST be refused with an error before any cut, and the file MUST stay as it was.
- **FR-008**: The form of the records and the rule for damaged records MUST stay as they are.
- **FR-009**: Reading the end of a recovery file that another program holds for a moment MUST wait for it, as saving does.
- **FR-010**: At its start the studio MUST look at the usual recovery file, and at every recovery file beside it (`recovery-<number>.mgj`) that no running window uses, and MUST offer the readable song of the one written last (the time of the file); the other files MUST stay unchanged and be named.

### Key Entities

- **Recovery file**: whole songs one after another, each with its length and check sum. The last whole one counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A file of 257 MiB gives its newest song (before: none).
- **SC-002**: After each save the file is at most 64 MiB, or holds two songs only, unless FR-004 applies.
- **SC-003**: 0 bytes are written for an unchanged song.
- **SC-004**: 0 recovery files that give no song are deleted or changed by the studio.
- **SC-005**: After a recovery file that gives no song, a later crash is offered at the next start (before: never, until the file was deleted by hand).

## Assumptions

- Song folders don't use this file.
- The autosave stays every 60 seconds.
- Reading waits for a file that another program holds the way MG-5245 made saving wait (FR-009).
