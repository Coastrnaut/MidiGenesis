# Feature Specification: A recording belongs to its song

**Feature Branch**: `feat/mg-4499-a-recording-belongs-to-its-song`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4499 (lost work, audit finding MG-522 of 2026-12-23): "The arm ends when another song is opened, keep() never writes into another song, an unreviewed
or running recording is asked about before closing or opening."

**The fault in this version**: Read in the code, not reproduced.

- The recorder remembers only the number of the armed track (`src/gui/midi_recorder.cpp:49`) and ends the arm only when the song shown has no track of that number
  (`:22-30`). Every song numbers its tracks from 1. So after another song is opened, one of its tracks is armed although nobody armed it.
- A recording that waits for Keep or Discard isn't tied to the song it was played for. Keep writes it into the armed number of whatever song is shown (`:150-167`). MG-5279 has repaired this part since: `keepNeverWritesIntoAnotherSong` was red only because of the arm.
- Opening another song asks about an unsaved song (`src/gui/document.cpp:746`, MG-4349), never about a recording. A song in a song folder isn't asked about at all.
- A recording that still runs goes on across the change, and its notes are then placed by the tempo of the new song (`:139`).
- Closing drops the recording without a question (`src/gui/mainwindow.cpp`, `closeEvent`). That part is specified in MG-4461.

## Clarifications

### Session 2026-12-23

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Does closing with a recording belong here or in MG-4461? → A: In MG-4461, also for a running recording. This feature uses its question for opening and doesn't
  change `closeEvent`.
- Q: May opening go on and the recording simply wait for its song? → A: Only where nobody chose to open (Undo, Redo, an earlier version). On
  the chosen ways the way back often has no Undo, so the question comes.
- Q: A composition ends while the person plays. Does a question interrupt them? → A: No. The composed song is kept (MG-3935), and stored in the open song folder first (FR-008); playing goes on.
- Q: Does the arm come back when the person returns to the first song? → A: No. Arming is always the person's own act (MG-522 FR-001). Only the waiting recording
  still knows its track.
- Q: Where do the notes go when their track was deleted? → A: Nowhere by themselves (MG-5279): Keep is refused, the recording waits, and "Use the armed track" gives it to another track.

### Session 2026-12-28, when building

Built after MG-4461 and MG-5279, which changed what this feature found. Defaults of the builder, each easy to take back:

- Q: For how long is Compose refused? → A: While a recording runs or waits and a composed song waits already or is being made. When the recording is decided, a new composition takes the place of a kept song as before (MG-4843).
- Q: Where in the song folder is the composed song stored? → A: On a new branch "Composed song <date and time>" that starts at the version shown. Nothing else in the folder changes.
- Q: A composed song that was made for another folder? → A: It isn't stored in the one that is open now, and the notice says that it is only in this window.
- Q: Does a change of the tempo of the same song count while a recording runs? → A: Yes, as before: the notes keep their seconds. What is heard doesn't follow such a change (research.md); that is MG-5302.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Opening another song asks about the recording first (Priority: P1)

A person plays a part and stops. The review window is open. They open another song. The studio asks what shall happen to the recording before anything changes.

**Why this priority**: a played part can't be made again exactly.

**Independent Test**: record with the test input, stop, open a second song: the question comes and the first song stays until it is answered.

**Acceptance Scenarios**:

1. **Given** a recording that waits, **When** the person opens another song and chooses "Keep recording", **Then** the notes are in the first song as one step, then the
   question about an unsaved song follows where it does today, and then the other song opens.
2. **Given** a recording that waits, **When** the person chooses "Discard recording", **Then** the first song is unchanged and the other one opens.
3. **Given** a recording that waits, **When** the person chooses "Go back", presses Escape or closes the question, **Then** nothing is opened, the recording still
   waits and the review window is in front.
4. **Given** a recording that runs, **When** the person opens another song, **Then** the recording stops first and the same question comes, if a note was played.

### User Story 2 - No track of the new song is armed by itself (Priority: P1)

**Why this priority**: otherwise the next recording goes into a track the person never chose.

**Independent Test**: arm a track, open a second song that has a track of the same number: nothing is armed and Record says so.

**Acceptance Scenarios**:

1. **Given** an armed track, **When** another song is shown, **Then** no track is armed, the menu shows it, and the status bar says that the arm ended.
2. **Given** that, **When** the person starts a recording, **Then** it is refused with the present text "Arm a track first".
3. **Given** an armed track, **When** the same song is edited, undone, saved or switched to another branch, **Then** it stays armed as today, as far as the studio can tell that it is the same song. A version that this session has not shown before counts as another song (FR-006).

### User Story 3 - Keep never writes into another song (Priority: P1)

A song can also change without a question: a composition ends, or Undo goes back to the song before.

**Why this priority**: a wrong Keep damages a second song and takes the notes away from the first.

**Independent Test**: let a recording wait, bring another song in by Undo: Keep is refused with the reason; Redo, then Keep: the notes are in the right song.

**Acceptance Scenarios**:

1. **Given** a waiting recording and another song in the window, **When** the person presses Keep, **Then** nothing is written, the recording still waits, and the text
   names the song it belongs to.
2. **Given** that, **When** the person comes back to the first song by Undo or Redo and presses Keep, **Then** the notes are in the track they were played for, without arming it
   again.
3. **Given** a waiting or running recording, **When** a composition ends, **Then** the composed song isn't put in place but kept, with the present notice and its
   button "Use the composed song"; the button asks the question of Story 1.
4. **Given** the same and an open song folder, **When** a composition ends, **Then** the composed song is on a branch of its own there, the song shown is unchanged, and the notice names the branch.
5. **Given** a recording that runs or waits and a composed song that waits, **When** the person presses Compose, **Then** nothing is composed or sent, and the text gives the reason.
6. **Given** two compositions under way, **When** a recording starts and both end during it, **Then** both songs are kept, and each can be put in place.

### Edge Cases

- The file to open is damaged or missing, or the open is refused because the window already has a song folder: no question about the recording.
- The song folder to open turns out to be damaged, or a lock refuses the new song, after the answer: the present song stays; kept notes are in it, a discarded recording is gone because the person said so.
- Recording runs but no note was played, or the count-in still runs: the recording ends and no question comes.
- Keep is refused (the track was locked or deleted): nothing is lost; the studio stays open and says why; the recording still waits. Switching the arm off doesn't refuse Keep.
- The person armed another track of the same song while the recording waited: the notes go into the track they were played for. If that track is gone, Keep is refused (MG-5279).
- A window without the notice area keeps the composed song, too: its status bar says so, and the menu Generate offers it.
- The new song was made in its own folder already (new AI song): "Go back" leaves it there with the present message "saved in …, but not opened".
- The person keeps the recording and then answers Cancel about the unsaved song: the notes stay in the song as a step that Undo takes back, and the text says only that nothing was opened.
- Closing while the recording belongs to another song than the one shown: MG-4461 asks; Keep is refused there and the studio stays open.
- A kill or a crash: the recording is lost, as today (MG-522 FR-012).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before another song replaces the one shown on a way the person chose (project file, recent song, library, import, song text, New, New song..., new AI
  song, the kept composed song), the studio MUST ask about a waiting recording. The question comes before the one about the unsaved song and before anything is changed.
- **FR-002**: The question MUST be the one of MG-4461 (number of notes, track, Keep recording, Discard recording, Go back as the default), with the words for opening.
- **FR-003**: A running recording MUST be stopped before the question; without a note there is no question.
- **FR-004**: Go back or a refused Keep MUST leave the song, its Undo steps, the recording and the folder or file to open unchanged.
- **FR-005**: When another song is shown, on any way, the arm MUST end and the status bar MUST say so.
- **FR-006**: A recording MUST stay tied to its song and its track. Keep MUST write only into that song, and otherwise refuse with the song's title and leave the
  recording waiting. A version reached by Undo, Redo or History that this session has not shown before MUST be treated as another song: Keep is refused and the recording waits. A new edit stays in the song shown.
- **FR-007**: The notes of a recording MUST be placed by the tempo of the song they were played for, also when the recording ends because the song changed.
- **FR-008**: A composition that ends while a recording runs or waits MUST NOT replace the song. If a song folder is open, the composed song MUST be stored there first, without becoming the song shown; if that fails, or no folder is open, the notice MUST say that it is only in this window. While a recording runs or waits and one composed song waits or is being made, Compose MUST be refused with the reason. Compositions that were under way before the recording MUST all be kept, each with its own notice.
- **FR-009**: Without a waiting or running recording every way of opening MUST ask as today.
- **FR-010**: The guide MUST say that a recording belongs to its song, that opening asks about it and that the arm ends.

### Key Entities

- **Recording that waits**: its notes, the song and the track it was played for. Held in the window only, never stored (MG-522 FR-012).

## Success Criteria *(mandatory)*

- **SC-001**: On 0 of the ways of FR-001 (10 in the test) a waiting recording goes, or changes songs, without an answer.
- **SC-002**: After another song is shown, 0 tracks are armed, on every way and after Undo and Redo.
- **SC-003**: 0 notes of a recording reach a song other than its own; after coming back all of them can be kept, note for note.
- **SC-005**: 0 composed songs are lost or replace the song while a recording runs or waits.
- **SC-004**: The tests of MG-522 and MG-4349 pass unchanged.

## Assumptions

- MG-4461 and MG-5279 are built; the question exists in MG-4461, and what Keep refuses in MG-5279. This feature adds the words for opening and the callers.
- MG-4349 is in this version; its question and its order stay.
- A branch of the same song is the same song. A branch that shows another song counts as another song.
- Exporting an archive and restoring a backup make a new file or folder and open no song, so they don't ask.
- Nothing is sent to an AI. Nothing new is stored except the composed song of FR-008, in the song folder that is open.
