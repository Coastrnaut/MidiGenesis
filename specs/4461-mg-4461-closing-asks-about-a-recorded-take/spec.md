# Feature Specification: Closing asks about a recorded take that was neither kept nor discarded

**Feature Branch**: `feat/mg-4461-closing-asks-about-a-recorded-take`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4461 (lost work, fault F5 of the reading search of 2026-12-23): "Closing asks about a recorded MIDI take that was neither kept nor discarded. With
MG-4441." Read, not reproduced.

**The fault in this version**: the notes of a recording wait in the window until the person chooses Keep or Discard (`src/gui/midi_recorder.cpp:125-143`). The
song isn't unsaved because of them, and closing the studio never looks at them (`src/gui/mainwindow.cpp:3462`, `closeEvent`). So the take is gone without a word,
in a song folder too. A second recording is refused while a take waits ("Keep or discard the last recording first."), so the program itself treats it as undecided.

## Clarifications

### Session 2026-12-23

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Does the question also offer "Keep quantized"? → A: No. As played is the full take; the quantized one can only be judged in the review window, which "Go back"
  brings to the front.
- Q: May the take be saved somewhere instead of asking? → A: No. MG-522 FR-012 says that a waiting take isn't stored, and a question is enough here.
- Q: The person keeps the take and then answers Cancel in the question about the unsaved song. What about the take? → A: It stays in the song as a step that Undo takes
  back. The studio stays open.
- Q: Does stopping a running recording need a question of its own? → A: No. Closing stops it, and the question about its notes comes at once. "Go back" doesn't start the
  recording again.

### Session 2026-12-28

Built on MG-5279 (a take is kept on the track it was played for). Read again at 6ce317f03b: `closeEvent` still never looks at a take.

- Q: Which track does the question name after the person armed another one? → A: The one the take was played for, where Keep writes it (MG-5279).
- Q: Another song was opened while the take waited. What does Keep do? → A: It is refused as in the review window (MG-5279): the studio stays open and says why;
  Discard and Go back work as always, and in the review window the person can give the take to the armed track.
- Q: What about a crash? → A: Still lost. MG-5280 (a waiting take is stored) covers it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The take isn't lost by closing (Priority: P1)

A person plays a part on the keyboard and stops. The review window opens. They close the studio without choosing. The studio must ask first.

**Why this priority**: a played part can't be made again exactly.

**Independent Test**: record with the test input, stop, close the window: it stays open until the question is answered.

**Acceptance Scenarios**:

1. **Given** a take that waits, **When** the person closes the studio and chooses "Keep recording", **Then** the notes are in the song as one step, exactly as "Keep
   recording" in the review window does it, and closing goes on with its other questions (a song outside a folder is now unsaved and is asked about).
2. **Given** a take that waits, **When** the person chooses "Discard recording", **Then** the song is unchanged and closing goes on.
3. **Given** a take that waits, **When** the person chooses "Go back", presses Escape or closes the question, **Then** the studio stays open, the take still waits
   and the review window is in front.
4. **Given** a recording that still runs, **When** the person closes the studio, **Then** the recording stops, its notes wait as a take, and the same question comes.

### Edge Cases

- Recording runs but no note was played, or the count-in still runs: there is nothing to lose; the recording ends and no question comes.
- Keep is refused (the track was locked or deleted, or another song is open): nothing is lost; the studio stays open and says why; the take still waits.
- The song can't be saved after Keep: the notes are in the song once, and no take waits any more. The present questions about a failed save follow; "close anyway" there says that changes are lost, and now they include
  the kept notes.
- An AI answer waits too: its question comes first, as today (MG-4260); "Go back" in either question leaves everything open.
- Windows logs off or shuts down: the take is lost, as in a crash, and as before this feature. The program stores the song there and asks nothing. Not changed here (MG-5280).
- A kill or a crash: the take is lost, as today. MG-522 FR-012 says that a waiting take isn't stored. Not changed here (MG-5280).
- Opening another song while a take waits: not part of this feature; see Assumptions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Closing the studio MUST ask about a take that waits, before the song is saved or anything is closed. Only the questions about AI answers come earlier.
- **FR-002**: The question MUST name the number of notes and the track, and offer Keep recording, Discard recording and Go back. Go back MUST be the answer for Enter,
  Escape and the close button.
- **FR-003**: Keep recording MUST do exactly what the same button of the review window does: one step in the song, the notes as played, locks checked.
- **FR-004**: A refused Keep MUST leave the take waiting and the studio open, and MUST say why.
- **FR-005**: Closing while a recording runs MUST stop it and ask when it holds at least one note.
- **FR-006**: Without a waiting take and without a running recording, closing MUST be as today.
- **FR-007**: The guide MUST say that a recording has to be kept or discarded and that closing asks about it.

### Key Entities

- **Take**: the notes of one recording that wait for Keep or Discard.

## Success Criteria *(mandatory)*

- **SC-001**: In 0 of 4 ways in which the person closes the studio with a take (after stop, while recording; song file, song folder) the take goes without a question.
- **SC-002**: After Keep, the reopened song holds the played notes, note for note, in 2 of 2 kinds of song.
- **SC-003**: After Go back the same take can still be kept: same number of notes, same track.
- **SC-004**: Closing without a take shows no new question.

## Assumptions

- MG-4441 (closing asks about every running paid request) changes the same function. Whoever comes second adds the question to the same row of questions; the
  order is: AI answers, then the take, then the song.
- A take that waits while another song is opened is a separate question (MG-4499). Until then the take waits and Keep is refused there (MG-5279).
- The closing question keeps the notes as played. For the quantized notes the person goes back to the review window, where the preview is.
- Nothing is sent to an AI; the question holds a number and a track name, no notes.
