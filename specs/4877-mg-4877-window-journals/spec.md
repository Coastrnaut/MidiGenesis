# Feature Specification: Every studio window keeps its unsaved song in a recovery file of its own

**Feature Branch**: `feat/g18-group4` (first written on `feat/mg-4877-window-journals`)

**Created**: 2026-12-25, cut down to what MG-4496 leaves open on 2026-12-29

**Status**: Draft

**Input**: MG-4877: "Two studio windows can share a recovery journal, recovery.mgj." It also covers MG-4459 (two studios, both stopped) and MG-5305 (a second start offers the file of a running window).

## Overview

A song that isn't in a song folder is saved every minute into a recovery file. When the studio did not close normally, the next start offers the last saved state.

Every window starts with the same file, `recovery.mgj`. This loses work:

1. Two windows are open with two unsaved songs. Both write into the same file, and the next start offers only the song that was written last.
2. One window closes normally and deletes the file. The other window's unsaved song is gone with it.
3. A window that starts while another one runs is offered the other window's song, and can delete it.
4. While the question is open for more than a minute, the new window can write into the file that it is asking about.
5. When the restored file can't be written, for example because it is read-only, the window saves nothing more.

## What MG-4496 already does

The first version of this feature also had the rules below. MG-4496 was built later in another way and has them, so they aren't here any more.

| First version | Now |
|---|---|
| FR-005 to FR-007: one question for every file, each with title and time | MG-4496 FR-010 (ruling 511): the file written last is offered; the others stay unchanged and are named; a later start offers them |
| FR-012: at most 64 MiB, with one state | MG-4496 FR-002, FR-003: cut down to two states in one step |
| FR-013: read from the end | MG-4496 FR-001 |
| FR-014: files that can't be read are named at each start | MG-4496 FR-006: named once and moved aside |

## Clarifications

### Session 2026-12-25

- Q: Is a recovery file offered in a window that was started with a song folder? → A: No, as before. It waits for a start without one.
- Q: What if the restored file can't be written? → A: The window goes on in a new file and keeps the old one until the song is saved (ruling 337).

### Session 2026-12-29

- Q: When does a second window take its own name? → A: When it starts, not at the first autosave. MG-4496 already marks the file in use at the start.
- Q: Does a window with a song folder keep the usual file marked? → A: No. It writes no recovery file, and a marked file would not be offered in another window.
- Q: What happens to an autosave while the question is open? → A: It waits. The next one, a minute later, writes beside the file.
- Q: What if the system can't make the lock that tells which window runs? → A: As in MG-4496: the window goes on as if it were the only one. MG-5164 asks for more and is still open.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two windows, two songs, nothing lost (Priority: P1)

A person works on two unsaved songs in two windows.

**Why this priority**: the recovery file is the only copy of the unsaved work.

**Independent Test**: two studio programs with a song each, both stopped without a close, then two starts.

**Acceptance Scenarios**:

1. **Given** two windows with unsaved songs, **When** both save themselves, **Then** each song is in a file of its own.
2. **Given** the same two windows, **When** one of them stops or closes normally, **Then** the file of the other is unchanged.
3. **Given** a window that runs, **When** a second window starts, **Then** the second one doesn't offer, change or delete the first one's file.
4. **Given** both windows stopped without a close, **When** the studio is started twice, **Then** both songs come back.

### User Story 2 - The song that is offered stays as it is (Priority: P1)

A person starts the studio after a crash and leaves the question open, or restores a song whose file can't be written.

**Why this priority**: the offered file is the only copy of the work.

**Independent Test**: an autosave while the question is open; a read-only recovery file that is restored.

**Acceptance Scenarios**:

1. **Given** the question is open, **When** the window saves itself, **Then** the file that the question is about is unchanged.
2. **Given** a restored song whose file is read-only, **When** the window saves itself, **Then** the new state is in a new file, the old file is unchanged, and saving the song deletes both.
3. **Given** scenario 2 and a stop without a close, **When** the studio starts, **Then** it offers the newer state and keeps the older file.

### Edge Cases

- All 99 names are taken: autosave is off in this window, and the person is told at the start and at the first autosave.
- A window with a song folder runs: the next window without one still gets the usual file and its song offered.
- Two windows start at the same moment after a crash: the second one takes a name of its own and doesn't offer the usual file.
- The window goes on beside a read-only file and that new file can't be written either: the autosave fails as today, the new file isn't left half-written, and the next autosave tries both again.
- A song that is too large to be read back is refused as MG-4496 says; it isn't tried in another file.
- A file can't be deleted when the song is saved: it stays and is offered again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each window MUST write its unsaved song into a recovery file that no other running window uses.
- **FR-002**: A window MUST NOT write, offer or delete the recovery file of another window that runs.
- **FR-003**: When a window ends in any way, its file MUST become free for the next start without any step by the person.
- **FR-004**: A window MUST NOT write into a file that holds an earlier window's saved state, unless the person restored that song in this window. This holds while the question is open too.
- **FR-005**: A window that shows a song from a song folder MUST NOT keep another window from offering a recovery file.
- **FR-006**: A normal close, a save, or the answer "don't save" when the window closes or another song is opened, MUST delete only this window's own file, and the file that its song was restored from (FR-007).
- **FR-007**: When the file that a song was restored from can't be written, the window MUST save itself in a new file and MUST keep the old one unchanged until FR-006 deletes both.
- **FR-008**: The names, the format of the files, the question and its answers MUST stay as they are. Accepted when a recovery file written before this change is offered and restored with the same question and answers, and "don't save" when another song is opened deletes only this window's own file and the file that its song was restored from.

### Key Entities

- **Recovery file**: `recovery.mgj` and `recovery-2.mgj` to `recovery-99.mgj`, with the saved states of one window's song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Two studio programs that run at the same time and are both stopped leave 2 songs, and 2 starts bring back 2 of 2.
- **SC-002**: In every tested ending of one window, 0 bytes of another window's file change.
- **SC-003**: 0 bytes of the file that a question is about change while the question is open.
- **SC-004**: With a read-only restored file, the next autosave succeeds and 0 bytes of the old file change.

## Assumptions

- MG-4496 is there: its way of telling which recovery file a running window uses, and its offer, are used.
- One window shows one song, so one start restores one song.
- An older version of the studio that is open at the same time doesn't know the locks and still uses `recovery.mgj`.
- Two sign-in sessions of one person on Windows aren't kept apart.
- When an older version has mixed the saved states of two windows in one `recovery.mgj`, only the last song in it is offered.
