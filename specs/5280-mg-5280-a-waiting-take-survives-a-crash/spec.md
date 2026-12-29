# Feature Specification: A recording that waits survives a crash

**Feature Branch**: `platform/macos-arm64` (spec only; no code before the lead has looked at it)

**Created**: 2026-12-28

**Status**: Draft, mended after the outside readings of 10c1047fc2 and d55342153f. The lead agrees with the three proposals; the owner's answer is open.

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
| **A. A readable file in the local application data folder of this account, where `recovery.mgj` is (proposed)** | Outside the song, as the scope says. Works the same on Windows, macOS and Linux. Unsaved songs are there as readable text already (`recovery.mgj`), and sometimes unsaved edits (MG-4370), so it is no new kind of place. The local folder isn't carried to a server with a roaming profile | Everybody who can use this account can read the notes. Backups of the account contain them. The file stays when the song's folder is deleted |
| B. The same place, encrypted for this account | A copied disk or backup doesn't show the notes | Can't be read after a move to another computer or a lost account password: the recording is then lost. On macOS and Linux it needs the system's key store, which can ask the person a question, also while they play. Protects the unreviewed notes only; the same notes are readable in the song after Keep |
| C. In the song's folder | Goes with the song to another computer | Against the scope. Sync programs and shared folders carry playing to others that the person hasn't approved. A song in a single file has no folder. A read-only song can't take it |
| D. Only after the person switched it on | Nothing is written without a yes | Who doesn't know the switch loses the recording, as today |
| E. Only when the studio closes or the session ends | Fewer files | Doesn't help in a crash or a power cut. It is the planted fault of this feature |

### D2. How long does it stay when nobody decides?

| Way | Risk |
|---|---|
| **Until Keep or Discard (proposed)**, with a list where every stored recording can be deleted | Old playing can lie there for years when its song is never opened again. The list is what makes that visible, also for copies that can't be read |
| Deleted after a time, for example 30 days | The studio deletes something played, without a question |
| Until Keep or Discard, without a list | The person can't find or delete a recording whose song is gone |

### D3. Is a recording stored while it still runs?

| Way | Risk |
|---|---|
| **No (proposed)**: only once it waits; the scope says so | A crash in the middle of a long recording loses everything since its start: after 40 minutes of playing, all 40 minutes. This is the largest loss that stays, so the guide says it |
| Yes, every few seconds | More of the person's playing is written, also unfinished playing that they stop and discard at once. It is work of its own: MG-5307 |

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is the writer's careful default and can be changed. D1, D2 and D3 are not answered here.

- Q: When does Keep remove the stored copy? → A: When the song that has the notes is itself safe on the disk: as a stored version in its folder, or as a file saved with Save or Save as. The autosaved state doesn't count, because it isn't flushed to the disk and can go away. A recovery copy or an export doesn't count either, because they don't save the song. The lead's scope says "Keep removes it"; the lead agreed to this difference on 2026-12-28.
- Q: How is a song recognised after a crash? → A: A song in a folder by its own number, a single file by its place together with its title, and a song brought back from the recovery file by a random mark that stands in both files. The name of the recovery file isn't enough: the names are used again in each session. When only the place fits, the recording is in the list and isn't offered. When a folder with the same number is opened at another place, and the first place still holds that song, it is a copy and is offered nothing.
- Q: When is a track the same one? → A: Number, name and notes as they were when the recording ended. If a crash also took unsaved edits of this track, Keep is refused and "Use the armed track" is the way on. That costs a click; the other way could write into a wrong track.
- Q: What if the system stops the shutdown again? → A: The recording was stopped and waits in the review window, as after Stop.
- Q: What if a copy can be neither deleted nor marked? → A: The text says so, the studio tries again while it runs and when it closes, and only if all of that fails is the recording offered once more.
- Q: Which states has a stored copy? → A: Three. "Waits": undecided. "Kept": the notes are in the song, but the song isn't safe yet. "Done": discarded, or kept and the song is safe; only the deletion is left.
- Q: From when are the song and the track noted? → A: From the start of the recording, and again at each change of the same song. When another song is shown, the recording ends with what was noted before, because the window already holds the new song then.
- Q: The program ends after the song was stored and before the copy went. Is the person asked? → A: No. When all kept notes are in that track, the copy is deleted without a word.
- Q: The person takes Keep back with Undo and saves. → A: The copy goes with that save; Undo was the person's choice.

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
5. **Given** a song in a single file with unsaved changes and a recording that waits, **When** the program is ended by force and the person restores the autosaved song, **Then** the review window comes with the recording. The same holds for a song that was never saved.
6. **Given** a stored copy that is damaged, or that another program holds, **When** its song is opened, **Then** the damaged one is named and left where it is, and the held one is kept and tried again at the next opening.
7. **Given** a stored recording, **When** its content is looked at, **Then** it holds what FR-003 lists and nothing else.

### User Story 2 - The end of the session doesn't lose it (Priority: P1)

The computer is shut down, restarted or signed out while a recording waits or runs.

**Why this priority**: no question can be asked then, so storing is the only help.

**Independent Test**: send the system's message for the end of the session while a recording waits, and again while one runs; open the song in a new window.

**Acceptance Scenarios**:

1. **Given** a recording that waits, **When** Windows ends the session, **Then** nothing is asked, and the recording comes back when the song is opened.
2. **Given** a recording that runs and holds a note, **When** Windows ends the session, **Then** it is stopped and stored first, and comes back as in scenario 1.
3. **Given** scenario 1 or 2, **When** the session ends, **Then** the review window doesn't open. It opens when the end of the session was called off.

### User Story 3 - What was decided leaves nothing behind (Priority: P1)

**Why this priority**: otherwise a discarded recording comes back, and playing that the person threw away stays on the disk.

**Independent Test**: Keep once and save, Discard once, in the review window and in the question at closing: after each, no stored recording is left, and the next opening asks nothing.

**Acceptance Scenarios**:

1. **Given** a recording that waits, **When** the person keeps it (as played or quantized), **Then** the stored copy goes once the notes are in the song, and not before.
2. **Given** the same, **When** the person discards it, **Then** the stored copy goes at once.
3. **Given** a refused Keep (locked track, another song), **Then** the stored copy stays.
4. **Given** a stored copy that can't be deleted just now, **When** the person has decided, **Then** the text says that it is still there. If the recording was discarded, or the song is safe, the next start deletes the copy without offering it.
5. **Given** a crash after Keep and before the song is safe on the disk, **When** the song is opened, **Then** the notes aren't in it, and the review window offers the recording again.
6. **Given** a crash after the song with the kept notes was stored and before the copy went, **When** the song is opened, **Then** nothing is offered and the copy is deleted.
7. **Given** a song in a folder that refuses to store the kept notes and takes them out again, **Then** the recording waits again.

### User Story 4 - It never comes to a wrong song or track (Priority: P1)

After a crash the song can be older than the recording, or somebody can have changed it.

**Why this priority**: MG-5279 and MG-4499 promise this within a session; it must hold across two.

**Independent Test**: store a recording, change the song's file from outside, open it: Keep is refused with the reason, and "Use the armed track" works.

**Acceptance Scenarios**:

1. **Given** a stored recording, **When** another song is opened, **Then** nothing of it is shown.
2. **Given** a stored recording whose track isn't in the song as it was, **When** the song is opened, **Then** the review window shows the notes, Keep is refused with the reason (the track is gone, or the track has changed), and "Use the armed track" is the way on.
3. **Given** a second window with a recording that waits there, **When** the first window opens the same file, **Then** it isn't offered the recording of the running window. The same holds for a second window of the same studio.
4. **Given** a recording that runs, **When** another song is shown and the program is then ended by force, **Then** the recording comes back in the song it was played for, and in no other.
5. **Given** a recording for song B that waits in the window, **When** song A with a stored recording is opened, **Then** A's recording comes after the decision about B's.
6. **Given** two studios that start at the same time, **When** both open the song, **Then** exactly one offers the recording.
7. **Given** a stored recording of a song that was never saved, **When** a later session restores another song from a recovery file with the same name, **Then** the recording isn't offered there, and the list names it.
8. **Given** a stored recording of a song in a single file, **When** that place now holds a song with another title, **Then** the recording isn't offered there, and the list names it.

### User Story 5 - The person can see and delete what is stored (Priority: P2)

Follows D2; with its third answer this story goes.

**Why this priority**: a song can be deleted or never opened again.

**Independent Test**: store two recordings of two songs, delete one song, open the list: both are named; delete both.

**Acceptance Scenarios**:

1. **Given** stored recordings, **When** the person opens the list, **Then** each shows the song's title, the track, the number of notes and when it was played, and can be deleted after a question.
2. **Given** a recording of a song that was never saved, **When** the studio starts, **Then** a notice says that it waits; from the list the person can bring it into the song that is open, through "Use the armed track".
3. **Given** a recording that waits in another running window, **Then** the list shows it as "open in another window", without Delete.
4. **Given** a copy that can't be read, **Then** the list shows it by its file name, with Delete.

### Edge Cases

- The copy can't be stored (disk full, folder without write access): the review window comes as today and says that the recording is only in this window. Nothing else is stopped.
- The song was never saved and has no file: there is nothing to open. See User Story 5, scenario 2. If the studio brings that song back from the recovery file of the same window, the recording comes with it (User Story 1, scenario 5).
- The song's file was moved or renamed: a song in a folder is still recognised; a single file isn't, and its recording is found through the list. The same holds when the title was changed and the crash took that change.
- The song folder was copied: the recording is offered only at the first place, as long as the song is still there.
- The song is opened for reading only: the review window doesn't come; the recording stays stored.
- Several recordings of one song, from several crashes: they come one after the other, the oldest first.
- The stored copy is damaged, or of a newer version of the studio: it isn't shown as notes and not deleted; the text names it. The person can delete it in the list.
- The person decides nothing and closes: MG-4461 asks as today. "Go back" and a crash afterwards: it is still stored.
- A window that asks no questions: the status bar says that a recording waits.
- The lock that shows whose recording it is can't be made: the recording isn't offered, but the list names it.
- The program is stopped in the middle of writing a copy: the unfinished file is removed at the next start.
- The disk was full: the studio tries again at the end of the session and at Go back.
- The input was lost while recording: that note is stored, too.
- "Use the armed track" before the crash: the new track counts afterwards.
- No note was played: nothing is stored.
- More than 100,000 notes: the recording waits only in the window, and the text says so (FR-010).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A recording that begins to wait MUST be stored on this computer before the review window shows it. It is stored when a power cut in the next moment wouldn't lose it.
- **FR-002**: The place MUST be the local application data folder of this account, never one that a roaming profile carries to a server, and outside the song: not in its file, its folder, its history, an archive, a backup made by the studio or an export. (D1)
- **FR-003**: What is stored MUST be only: the notes with their times and strengths, where they start, the tempo they were played to, the track's number and name and a check number of its notes, the song's title, place and number, the random mark of the recovery file its window used, the state, how it was kept (as played, or quantized with grid and strength), the time of the recording, and whether the input was lost. No key, no AI request, no device name.
- **FR-004**: When its song is opened for writing, on any way, the review window MUST come back with it and say that it is from an earlier session. The order is: the question about the recovery file, the question about edits that could not be saved, the recording, the notices about Claude API requests. The first two can change the song.
- **FR-005**: Keep MUST note in the stored copy how it was kept before the notes go into the song, and take that back when Keep is refused or the song's folder gives the notes back. The copy MUST go when the song with the notes is stored as a version or saved as a file, or when the person gives the unsaved song up. The autosaved state, a recovery copy and an export don't count. Discard MUST remove it at once. A copy that is only left because it couldn't be deleted MUST NOT be offered.
- **FR-006**: A refused Keep and Go back MUST leave the stored copy.
- **FR-007**: At the end of the session a running recording MUST be stopped and stored. Nothing may be asked (on macOS see Assumptions), and the end of the session MUST NOT be held up for longer than today's saving of edits plus one second. The review window MUST NOT open while the session ends.
- **FR-008**: A stored recording MUST be offered only in the song it was played for, as noted while it was played: the same number; or the same place and title; or the song brought back from a recovery file with the same random mark. Its track counts as its own only when number, name and notes are as noted. When the track is gone, the rules and words of MG-5279 hold; when it is there but changed, Keep MUST be refused with its own words. When all kept notes are in the track already, the copy MUST be deleted without a question.
- **FR-009**: A recording that waits in another running window, of this studio or of another one, MUST NOT be offered, changed or deleted. What one window has begun to offer MUST belong to it until the decision.
- **FR-010**: When it can't be stored, the recording MUST wait in the window as today, and the text MUST say that it is only there.
- **FR-011**: A stored copy that is damaged or of a newer version MUST be named and left where it is. One that can't be opened just now MUST be kept and tried again at the next opening.
- **FR-012**: The person MUST be able to see every stored recording, also when its song is gone and also when the copy can't be read, and delete each that no running window holds. (D2)
- **FR-013**: Nothing MUST be sent anywhere, and the stored copy MUST be readable for this account only, as far as the system allows it.
- **FR-014**: The privacy guide MUST name the place, the content and the time it stays. Its sentence stands in contracts/words.md and MUST NOT go into the guide before the owner's yes.
- **FR-015**: MG-522 FR-012 MUST be read from then on as: "Arm state and quantize settings MUST NOT be stored, and a waiting recording MUST NOT be stored in the song." MG-4499's "Held in the window only, never stored" and MG-4461's answer that a crash still loses it change with it.
- **FR-016**: The questions at closing and at opening another song MUST NOT say that a stored recording is only in this window or lost. When it couldn't be stored, today's words stay.
- **FR-017**: The guide MUST say that a recording that still runs is not stored yet.
- **FR-018**: Unfinished files of a stopped writing MUST be removed at the next start.

### Key Entities

- **Stored recording**: one for each recording that waits. Content as FR-003. It begins before the review window and ends with Keep, Discard or a deletion in the list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The program is ended by force 20 times, at different moments after the review window became visible: 20 of 20 recordings come back, note for note. For a power cut: the file is flushed to the disk before the window shows.
- **SC-002**: After Discard, and after Keep once the song is safe on the disk, 0 stored recordings and 0 unfinished files are left, on all ways to decide (review window, question at closing, question at opening another song).
- **SC-003**: 0 notes of a stored recording reach a song or a track other than its own, except one that the person chose.
- **SC-004**: Storing a recording of 10,000 notes delays the review window by less than 0.2 s on an ordinary disk.
- **SC-005**: Archives, backups and exports made while a recording waits are byte for byte as without one.
- **SC-006**: The tests of MG-522, MG-4461, MG-5279 and MG-4499 pass unchanged, except where they check that nothing is stored or the words of FR-016.

## Assumptions

- MG-4461, MG-5279, MG-4499 and MG-4496 (whose recovery file it is) are built before.
- How long it stays doesn't depend on whether the song is in a folder or a single file.
- On macOS, and only there, the end of the session asks each window to close, so the question of MG-4461 comes there; if the person or the system then ends the studio by force, User Story 1 holds. To be checked on a Mac when building.
- One waiting recording per window, as today.

## Limits

- A recording that still runs is lost in a crash (D3). MG-5307 is to store it every few seconds.
- A damaged disk is not meant.
- Deleting a file doesn't wipe it from backups or snapshots of the computer.
