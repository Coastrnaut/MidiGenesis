# Feature Specification: A locked track is named as the reason, with the step that unlocks it

**Feature Branch**: `feat/g17-small-faults` (ledger id MG-5334, spec folder `specs/5334-mg-5334-locked-track-named`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5334; audit of MG-2662 (`audit-700/window-faults.md` 3, corrected by `closeout/reads-audit-window.md` finding 1).

## Background (facts at 99bcdd641e)

A locked track can't be edited in the piano roll. Three refusals don't help the person:

1. The locked track is the active one and the person clicks in the roll. The message says "Nothing can be edited here: track_locked (track N)."
   and the step that is spoken after it is "Choose an editable track with Alt+Down." The step that fits, to unlock the track, isn't told.
2. Several tracks are chosen and one of them is locked. A click on its note says only that the track "is not in the edit scope".
3. An edit that another part of the program hands to the editor gets the code `pianoroll.out_of_scope`; the spec of MG-2662 names
   `pianoroll.track_locked`.

A key that changes the selected notes says "Nothing is selected." while a locked track is active, although nothing in it can be selected.

In all of these nothing is changed; only the reason is wrong or missing.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which words name the lock? → A: "Nothing can be edited here: track N is locked." and "Track N is locked." The raw word `track_locked` no
  longer stands in the first message. The next step keeps its words of today: "Unlock the track in Track controls, or choose another track with
  Alt+Down."
- Q: Several tracks are chosen, none can be edited, and the reasons differ (one hidden, one locked). Which one is named? → A: The locked one,
  because the person chose it and one step makes it editable.
- Q: Focus mode, and the click hits a note of a locked track that isn't the active one? → A: As today: the message says how to make the track
  active. The next click then names the lock.
- Q: And the keyboard? → A: With nothing selected and nothing editable because of a lock, a command that changes the selected notes gives the
  same code and message as the click. When some chosen track can be edited, or no lock is the reason, it still says "Nothing is selected."
- Q: What does a direct edit get for a track that is locked and also outside the edit scope? → A: `pianoroll.track_locked`. The lock is the
  stronger reason: no choice of tracks would let the edit through.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns that the active track is locked and how to unlock it (Priority: P1)

**Why this priority**: it is the common case, and today a screen reader sends the person to another track.

**Independent Test**: make a locked track active in the window, click its note, read the message that is announced.

**Acceptance Scenarios**:

1. **Given** a locked track is active, **When** the person clicks in the roll, **Then** the message says that the track is locked and the next
   step is "Unlock the track in Track controls, or choose another track with Alt+Down."
2. **Given** the active track is hidden, or there is none, **When** the person clicks, **Then** the message and the next step are as before.
3. **Given** a locked track is active, **When** the person presses a key that deletes, moves, resizes or makes notes louder or softer, or uses
   duplicate, a typed velocity or quantize, **Then** the message and the next step are those of the click.

### User Story 2 - With several tracks chosen the lock is named (Priority: P1)

**Why this priority**: today nothing in the message speaks of a lock.

**Independent Test**: choose two tracks, one locked, and click a note of the locked one.

**Acceptance Scenarios**:

1. **Given** two chosen tracks, one of them locked, **When** the person clicks a note of the locked one, **Then** the message says that this
   track is locked and the next step is to unlock it.
2. **Given** a track that wasn't chosen, **When** the person clicks its note, **Then** the message still says that it isn't in the edit scope.

### User Story 3 - An edit given to the editor directly is refused with the lock's code (Priority: P2)

**Why this priority**: other parts of the program decide by the code.

**Independent Test**: hand the editor a move, a new note and a controller change for a locked track.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** such an edit is handed over, **Then** it is refused with `pianoroll.track_locked`.
2. **Given** an unlocked track outside the edit scope, **When** the same is done, **Then** the code is still `pianoroll.out_of_scope`.
3. **Given** any of these refusals, **When** the song is looked at, **Then** the song, its version and the undo list are unchanged.

### Edge Cases

- The scope changed between the start and the end of an edit: `pianoroll.scope_changed`, as before (checked first).
- Drawing into a locked track already names the lock; its words stay.
- Not part of this feature, as before: the line that names the edit mode ("Nothing can be edited (track_locked)."), copying with nothing
  selected, and the velocity and controller lanes below the roll, which say "Nothing is selected."
- Pasting onto a locked track says "not in the edit scope; choose a mapping", as before; it isn't part of this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A click in the roll while the active track is locked MUST be refused with `pianoroll.track_locked` and a message that names the
  track and its lock.
- **FR-002**: With several tracks chosen, a click on a note of a chosen, locked track MUST be refused in the same way; when no chosen track can
  be edited and at least one is locked, the message MUST name a locked one.
- **FR-003**: The announced next step for these refusals MUST be the one that unlocks the track.
- **FR-004**: A note edit, a new note and a controller edit for a locked track MUST be refused with `pianoroll.track_locked`, also when the
  track isn't in the edit scope.
- **FR-005**: The song, its version, the undo list and the lock MUST NOT change by any of these refusals. No lock check is weakened.
- **FR-006**: Without a selection, and with nothing editable because of a lock, deleting, moving, resizing, louder, softer, duplicate, a typed
  velocity and quantize in the roll MUST be refused as in FR-001.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 ways to edit a locked track name the lock (before: 0 with a fitting step).
- **SC-002**: 0 changes in the song, its version and the undo list.
- **SC-003**: 0 changes in the words for hidden, not editable, not chosen and missing tracks.
- **SC-004**: 8 of 8 commands of FR-006 name the lock (before: 0).

## Assumptions

- Nothing here sends, stores or asks for anything; there is no privacy effect.
- "Track controls" is the place where a track is unlocked today.
