# Feature Specification: A recording that waits survives a crash

**Feature Branch**: `platform/macos-arm64` (spec only; no code before the lead has looked at it)

**Created**: 2026-12-28

**Status**: Draft. Three decisions are open; see "Decisions that are not the writer's".

**Input**: MG-5280 (lost work), the lead's scope of 2026-12-28: "A take that waits is stored on this computer, outside the song, before the review window shows it; after a crash, a power cut or the end of the Windows session the review window comes back with it when its song is opened; Keep and Discard remove the stored copy." [planted: stored only at close]

**The fault in this version** (read in the code, not reproduced): the notes of a recording that waits for Keep or Discard are only in the window.

- A crash, a kill or a power cut loses them.
- When Windows ends the session, the studio saves edits (`src/gui/mainwindow.cpp`, `commitDataRequest`) but doesn't look at a recording. It is lost without a word, because no question may be asked at that moment.
- MG-522 FR-012 wanted it so: "Arm state, pending takes and quantize settings MUST NOT be persisted in the song or workspace". This feature changes that sentence for the waiting recording and for nothing else.

## Decisions that are not the writer's

Unreviewed playing is the person's own data. Today it leaves no trace unless they press Keep. The spec needs three answers from the lead or the owner. The rest of the text follows the **proposed** ones and says where another answer changes it.

### D1. Where is it stored, and how?

| Way | What is good | Risks |
|---|---|---|
| **A. A file in the studio's own data folder, readable (proposed)** | Outside the song, as the scope says. Works the same on Windows, macOS and Linux. Edits that could not be saved can be there already (MG-4370) | Everybody who can use this account can read the notes. Backups of the account contain them. The file stays when the song's folder is deleted |
| B. The same place, encrypted for this account | A copied disk or backup doesn't show the notes | Can't be read after a move to another computer or a lost account password: the recording is then lost. On macOS and Linux it needs the system's key store, which can ask the person a question, also while they play. Protects the unreviewed notes only; the same notes are readable in the song after Keep |
| C. In the song's folder | Goes with the song to another computer | Against the scope. Sync programs and shared folders carry playing to others that the person hasn't approved. A song in a single file has no folder. A read-only song can't take it |
| D. Only after the person switched it on | Nothing is written without a yes | Who doesn't know the switch loses the recording, as today |
| E. Only when the studio closes or the session ends | Fewer files | Doesn't help in a crash or a power cut. It is the planted fault of this feature |

### D2. How long does it stay when nobody decides?

| Way | Risk |
|---|---|
| **Until Keep or Discard (proposed)**, with a list where every stored recording can be deleted | Old playing can lie there for years when its song is never opened again. The list is what makes that visible |
| Deleted after a time, for example 30 days | The studio deletes something played, without a question |
| Until Keep or Discard, without a list | The person can't find or delete a recording whose song is gone |

### D3. Is a recording stored while it still runs?

| Way | Risk |
|---|---|
| **No (proposed)**: only once it waits; the scope says so | A crash in the middle of a long recording loses it, as today |
| Yes, every few seconds | More of the person's playing is written, also what they stop and discard at once; more work while playing, where a delay can be heard. It would be a feature of its own |

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is the writer's careful default and can be changed. D1, D2 and D3 are not answered here.

- Q: When does Keep remove the stored copy? → A: When the song that has the notes is itself safe on the disk: as a version in its folder, as a saved file, or in the studio's own autosaved state. The lead's scope says "Keep removes it". Taken word for word, a crash right after Keep would lose what a crash right before Keep doesn't. Until then the copy is marked as decided.
- Q: How is a song recognised after a crash? → A: A song in a folder by its own number, a single file by its place. When a folder with the same number is opened at another place, and the first place still holds that song, it is a copy and is offered nothing.
- Q: When is a track the same one? → A: Number, name and notes as they were when the recording ended. If a crash also took unsaved edits of this track, Keep is refused and "Use the armed track" is the way on. That costs a click; the other way could write into a wrong track.
- Q: What if the system stops the shutdown again? → A: The recording was stopped and waits in the review window, as after Stop.
- Q: What if a copy can be neither deleted nor marked? → A: The text says so, the studio tries again while it runs and when it closes, and only if all of that fails is the recording offered once more.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A recording comes back after a crash (Priority: P1)

A person plays a part and stops. The review window opens. Before they press Keep, the program or the computer fails. They open the song again, and the review window is there with their notes.

**Why this priority**: a played part can't be made again exactly.

**Independent Test**: record with the test input, stop, end the program by force while the review window is open, start it, open the song: the review window shows the same notes.

**Acceptance Scenarios**:

1. **Given** a recording that waits, **When** the program is ended by force and the song is opened again, **Then** the review window comes with the same notes, track and start, and it says that the recording comes from an earlier session.
2. **Given** that, **When** the person presses Keep recording, **Then** the notes are in the track they were played for, as one step that Undo takes back, and nothing is stored outside the song any more.
3. **Given** a recording that waits, **When** the program is ended by force at any moment after the review window became visible, **Then** scenario 1 holds.
4. **Given** the start of the studio with that song, the start screen, or a recent song, **When** the song is opened that way, **Then** the review window comes, too.

### User Story 2 - The end of the session doesn't lose it (Priority: P1)

The computer is shut down, restarted or signed out while a recording waits or runs.

**Why this priority**: no question can be asked then, so storing is the only help.

**Independent Test**: send the system's message for the end of the session while a recording waits, and again while one runs; open the song in a new window.

**Acceptance Scenarios**:

1. **Given** a recording that waits, **When** Windows ends the session, **Then** nothing is asked, and the recording comes back when the song is opened.
2. **Given** a recording that runs and holds a note, **When** Windows ends the session, **Then** it is stopped and stored first, and comes back as in scenario 1.

### User Story 3 - What was decided leaves nothing behind (Priority: P1)

**Why this priority**: otherwise a discarded recording comes back, and playing that the person threw away stays on the disk.

**Independent Test**: Keep once and save, Discard once, in the review window and in the question at closing: after each, no stored recording is left, and the next opening asks nothing.

**Acceptance Scenarios**:

1. **Given** a recording that waits, **When** the person keeps it (as played or quantized), **Then** the stored copy goes once the notes are in the song, and not before.
2. **Given** the same, **When** the person discards it, **Then** the stored copy goes at once.
3. **Given** a refused Keep (locked track, another song), **Then** the stored copy stays.
4. **Given** a stored copy that can't be deleted just now, **When** the person has decided, **Then** the text says that it is still there, and the next start deletes it without offering it, if it could be marked as decided.
5. **Given** a crash after Keep and before the song is safe on the disk, **When** the song is opened, **Then** the review window offers the recording and says that it may be in the song already.

### User Story 4 - It never comes to a wrong song or track (Priority: P1)

After a crash the song can be older than the recording, or somebody can have changed it.

**Why this priority**: MG-5279 and MG-4499 promise this within a session; it must hold across two.

**Independent Test**: store a recording, change the song's file from outside, open it: Keep is refused with the reason, and "Use the armed track" works.

**Acceptance Scenarios**:

1. **Given** a stored recording, **When** another song is opened, **Then** nothing of it is shown.
2. **Given** a stored recording whose track isn't in the song as it was, **When** the song is opened, **Then** the review window shows the notes, Keep is refused with the present words of MG-5279, and "Use the armed track" is the way on.
3. **Given** a second window with a recording that waits there, **When** the first window opens the same file, **Then** it isn't offered the recording of the running window.

### User Story 5 - The person can see and delete what is stored (Priority: P2)

Follows D2; with its third answer this story goes.

**Why this priority**: a song can be deleted or never opened again.

**Independent Test**: store two recordings of two songs, delete one song, open the list: both are named; delete both.

**Acceptance Scenarios**:

1. **Given** stored recordings, **When** the person opens the list, **Then** each shows the song's title, the track, the number of notes and when it was played, and can be deleted after a question.
2. **Given** a recording of a song that was never saved, **When** the studio starts, **Then** a notice says that it waits; from the list the person can bring it into the song that is open, through "Use the armed track".

### Edge Cases

- The copy can't be stored (disk full, folder without write access): the review window comes as today and says that the recording is only in this window. Nothing else is stopped.
- The song was never saved and has no file: there is nothing to open. See User Story 5, scenario 2. If the studio offers that song itself again after the crash, the recording comes with it only if it is certain that it is the same song.
- The song's file was moved or renamed: a song in a folder is still recognised; a single file isn't, and its recording is found through the list.
- The song folder was copied: the recording is offered only at the first place, as long as the song is still there.
- The song is opened for reading only: the review window doesn't come; the recording stays stored.
- Several recordings of one song, from several crashes: they come one after the other, the oldest first.
- The stored copy is damaged, or of a newer version of the studio: it isn't shown as notes and not deleted; the text names it.
- The person decides nothing and closes: MG-4461 asks as today. "Go back" and a crash afterwards: it is still stored.
- A window that asks no questions: the status bar says that a recording waits.
- The input was lost while recording: that note is stored, too.
- "Use the armed track" before the crash: the new track counts afterwards.
- No note was played: nothing is stored.
- More than 100,000 notes: the recording waits only in the window, and the text says so (FR-010).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A recording that begins to wait MUST be stored on this computer before the review window shows it. It is stored when a power cut in the next moment wouldn't lose it.
- **FR-002**: The place MUST be outside the song: not in its file, its folder, its history, an archive, a backup made by the studio or an export. (D1)
- **FR-003**: What is stored MUST be only: the notes with their times and strengths, where they start, the tempo they were played to, the track's number and name, the song's title, its place and number, a check number of the track's notes, the time of the recording, and whether the input was lost. No key, no AI request, no device name.
- **FR-004**: When its song is opened for writing, on any way, the review window MUST come back with it and say that it is from an earlier session. The question about edits that could not be saved comes first, because its answer can change the song.
- **FR-005**: Keep MUST mark the stored copy as decided at once, and remove it when the song with the notes is safe on the disk (a version in its folder, a saved file, or the autosaved state) or when the person gives the unsaved song up. Discard MUST remove it at once.
- **FR-006**: A refused Keep and Go back MUST leave the stored copy.
- **FR-007**: At the end of the session a running recording MUST be stopped and stored. Nothing may be asked, and the end of the session MUST NOT be held up for longer than today's saving of edits plus one second.
- **FR-008**: A stored recording MUST be offered only in the song it was played for. Its track counts as its own only when number, name and notes are as they were when the recording ended; otherwise the rules of MG-5279 for a track that is gone hold.
- **FR-009**: A recording that waits in another running window MUST NOT be offered, changed or deleted.
- **FR-010**: When it can't be stored, the recording MUST wait in the window as today, and the text MUST say that it is only there.
- **FR-011**: A stored copy that can't be read MUST be named and left where it is.
- **FR-012**: The person MUST be able to see every stored recording and delete it, also when its song is gone. (D2)
- **FR-013**: Nothing MUST be sent anywhere, and the stored copy MUST be readable for this account only, as far as the system allows it.
- **FR-014**: The privacy guide MUST name the place, the content and the time it stays. Its sentence stands in contracts/words.md and MUST NOT go into the guide before the owner's yes.
- **FR-015**: MG-522 FR-012 MUST be read from then on as: "Arm state and quantize settings MUST NOT be stored, and a waiting recording MUST NOT be stored in the song."

### Key Entities

- **Stored recording**: one for each recording that waits. Content as FR-003. It begins before the review window and ends with Keep, Discard or a deletion in the list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The program is ended by force 20 times, at different moments after the review window became visible: 20 of 20 recordings come back, note for note.
- **SC-002**: After Discard, and after Keep once the song is safe on the disk, 0 stored recordings are left, on all ways to decide (review window, question at closing, question at opening another song).
- **SC-003**: 0 notes of a stored recording reach a song or a track other than its own, except one that the person chose.
- **SC-004**: Storing a recording of 10,000 notes delays the review window by less than 0.2 s on an ordinary disk.
- **SC-005**: Archives, backups and exports made while a recording waits are byte for byte as without one.
- **SC-006**: The tests of MG-522, MG-4461, MG-5279 and MG-4499 pass unchanged, except where they check that nothing is stored.

## Assumptions

- MG-4461, MG-5279 and MG-4499 are built before.
- How long it stays doesn't depend on whether the song is in a folder or a single file.
- On macOS the end of the session asks each window to close, so the question of MG-4461 comes there; if the person or the system then ends the studio by force, User Story 1 holds. To be checked on a Mac when building.
- One waiting recording per window, as today.

## Limits

- A recording that still runs is lost in a crash (D3).
- A damaged disk is not meant.
- Deleting a file doesn't wipe it from backups or snapshots of the computer.
