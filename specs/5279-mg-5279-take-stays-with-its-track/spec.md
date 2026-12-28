# Feature Specification: A take is kept on the track it was played for

**Feature Branch**: `feat/mg-5279-take-stays-with-its-track`

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5279 (lost work, row MG-522 of the count of 2026-12-28): "A take is kept on the track that was armed when the recording started, also after disarming or arming another track; if that track is gone or locked, the take waits and the window says so." [planted: today's track]

**The fault in this version** (read in the code): a take that waits for Keep or Discard doesn't know its track. Keep writes into the track that is armed at that moment.

- Record arm switched off while recording ends the recording and shows it for review. Keep is then refused for ever: "the armed track no longer exists". Nothing brings the take back into the song except arming a track again, which no text says.
- Another track armed meanwhile gets the notes, without a word.

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is a careful default, not an answer of the owner.

- Q: Does a waiting take survive a crash, or does the window ask before closing? → A: Neither, in this feature. Closing is MG-4461, which has a finished spec (question with Keep, Discard, Go back, and new words for the owner). A crash loses the take as MG-522 FR-012 says; keeping it needs a store of its own and a further id. Both are named as limits below.
- Q: The track is gone. Do the notes go into another track that is armed now? → A: No. The take waits and the window says so. The acceptance says this; it replaces the same edge case in MG-4499's draft.
- Q: Switching the arm off no longer blocks Keep. Can the notes now reach another song that has a track of the same number? → A: They must not. Keep is refused while another song is shown. The question before opening another song stays with MG-4499.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A take isn't lost by switching the arm off (Priority: P1)

A person records a part and presses "Record arm active track" to end. The review opens. They press Keep recording.

**Why this priority**: a played part can't be made again exactly.

**Independent Test**: arm, record, switch the arm off through the menu, press Keep in the review window: the notes are in the track.

**Acceptance Scenarios**:

1. **Given** a recording that runs, **When** the person switches the arm off and presses Keep recording, **Then** the notes are in the track they were played for, as one step that Undo takes back.
2. **Given** a take that waits, **When** the person switches the arm off and presses Keep quantized, **Then** the quantized notes are in that track.
3. **Given** the same, **When** the take is kept, **Then** no track is armed by it.

---

### User Story 2 - A take never changes its track (Priority: P1)

**Why this priority**: notes in a wrong track damage that track and are missing in the right one.

**Independent Test**: record into track A, arm track B, press Keep: the notes are in A, and B is unchanged.

**Acceptance Scenarios**:

1. **Given** a take of track A that waits, **When** the person arms track B and presses Keep, **Then** the notes are in A, B is unchanged and B stays armed.
2. **Given** a recording into track A that runs, **When** the person arms track B and then stops, **Then** the text names A, and Keep writes into A.

---

### User Story 3 - A take whose track can't take it waits (Priority: P2)

**Why this priority**: rare, but then the take must not go either.

**Independent Test**: record into A, delete or lock A, press Keep: refused with the reason; undo that change, press Keep: the notes are there.

**Acceptance Scenarios**:

1. **Given** a take whose track was deleted, **When** the person presses Keep, **Then** nothing is written, the review window says that the track is gone, by its name, and that the recording waits, and the take is still there.
2. **Given** that, **When** the person takes the deletion back with Undo and presses Keep, **Then** the notes are in the track.
3. **Given** a take whose track was locked, **When** the person presses Keep, **Then** nothing is written, the review window names the lock, and the take waits until it is unlocked.
4. **Given** a take and another song in the window, **When** the person presses Keep, **Then** nothing is written into that song, the text names the song of the take, and the take waits.

### Edge Cases

- The same project file was opened again: it is the same song, and Keep works. (A song folder can't be opened a second time in one window.)
- Undo, Redo, the history or another branch bring a version that this session has not shown before: it may be another song, so Keep is refused and the take waits until the version of the take, or one made from it, is back. An edit stays in the song.
- The input was lost while recording: as today; the take belongs to its track.
- The take is discarded: as today, in every state above.
- No note was played: as today, nothing waits.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A take MUST belong to the track that was armed when its recording started.
- **FR-002**: Keep MUST write into that track only, whether that track, another one or none is armed now.
- **FR-003**: Keep MUST NOT change what is armed.
- **FR-004**: If the track is gone or locked, Keep MUST write nothing, the take MUST go on waiting, and the review window MUST say why; for a track that is gone, by the track's name.
- **FR-005**: While another song is shown, Keep MUST write nothing, the take MUST go on waiting, and the review window MUST name the song it belongs to.
- **FR-006**: Every text that names the track of a take MUST name the track it was played for.
- **FR-007**: One Keep MUST stay one step, and Undo MUST restore the song exactly (MG-522 FR-006, FR-007).

### Key Entities

- **Take that waits**: its notes, the track and the song it was played for. Held in the window only (MG-522 FR-012).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After the arm is switched off, before or after the end of the recording, all notes of the take can be kept.
- **SC-002**: 0 notes of a take reach a track or a song other than its own.
- **SC-003**: After every refused Keep all notes of the take are still there and can be kept once the reason is gone.
- **SC-004**: The tests of MG-522 pass unchanged.

## Assumptions

- Numbers of tracks don't change within a song.

## Limits

- Closing the studio with a take that waits still drops it without a question: MG-4461 (allocated, spec written, needs the owner's words).
- A crash or a kill loses a take that waits. Proposed sentence for a further id: "A take that waits is stored on this computer, outside the song, before the review window shows it; after a crash the review window comes back with it when its song is opened; Keep and Discard remove the stored copy. [planted: stored only at close]". It changes MG-522 FR-012.
- Opening another song asks nothing about the take: MG-4499.
