# Feature Specification: MG-421 Move and resize

**Feature Branch**: `worktree-agent-af14609098ad1970f` (spec directory `421-mg-421-move-and-resize`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-421 Move and resize: Drag preview with constrained pitch/time, edge handles and commit on release. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Cancellation restores original; lock/negative duration refused. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll (MG-413..MG-420) already moves selected notes by dragging their body and lengthens or
shortens them by dragging their end, with snapping (MG-417). This feature completes move and resize: a drag can be
constrained to pitch only or time only, notes get a start handle as well as an end handle, the preview states exactly
what will change, and the change is committed once, on release. Cancelling a drag leaves the song and the selection
exactly as they were; locked notes and tracks and any change that would give a note zero or negative length are
refused.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Is the constrained axis fixed once chosen or re-evaluated while dragging? → A: Re-evaluated on every pointer move from the total displacement since the press (larger pixel distance wins, ties time), so the musician can switch by moving further along the other axis; the result is never accumulated from previous moves.
- Q: How is a start-handle resize represented in the single edit path? → A: As its own edit kind "resize start": one shared tick delta added to each target's start and subtracted from its length (end fixed); validated like the other kinds (scope token, IDs, owning track, locks, ranges) and labelled "Resize start of N notes" for undo.
- Q: What is durable and when? → A: Only the released edit, submitted once through the edit sink (StudioDocument::apply today: one undo step; in workspace mode the sink's apply becomes one workspace version). Drag, handle and constraint state is never persisted.
- Q: How is "cancellation restores original" demonstrated? → A: A Qt-free randomized driver serializes the song and records the selection before each press, performs random moves (with and without the modifier, both handles), cancels at a random point (Escape, scope change, tool change, song sync) and asserts identical song bytes, identical selection and zero edits; a widget test asserts the document revision and undo count are unchanged after Escape and after focus loss.
- Q: How is "negative duration refused" demonstrated given the preview clamps? → A: Both layers: the gesture driver asserts no produced edit ever yields a length below one tick, and directly constructed resize-end/resize-start edits that would are refused by the edit path with pianoroll.edit_nonpositive_length (song unchanged); existing out-of-range checks for other kinds keep pianoroll.edit_out_of_range.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Move with an axis constraint (Priority: P1)

The musician drags selected notes. Holding the constrain modifier while dragging keeps the move on one axis: pitch
only (time unchanged) or time only (pitch unchanged), whichever axis the pointer has moved further along (in pixels)
since the press. Releasing the modifier returns to a free move. The moving notes are drawn as a preview outline at
their target position and a status text states the change (e.g. "Move 3 notes: +480 ticks, -2 semitones, time only").

**Why this priority**: Core of the feature (constrained pitch/time).

**Independent Test**: For random drags with the modifier held, the resulting edit changes only the dominant axis and
equals the unconstrained edit on that axis.

**Acceptance Scenarios**:

1. **Given** a selected note, **When** the musician drags 40 px right and 5 px down with the constrain modifier held, **Then** the edit moves it in time only.
2. **Given** a drag 3 px right and 60 px up with the modifier held, **Then** the edit changes pitch only.
3. **Given** the modifier is released during the drag, **Then** the preview returns to the free move.

---

### User Story 2 - Resize from either edge (Priority: P1)

Pointing at the left or right edge of an editable note shows a resize handle (pointer shape and status text). Dragging
the end handle changes the length with the start fixed; dragging the start handle moves the start with the end fixed.
With snapping the dragged edge lands on the grid. The whole selection changes by the same amount.

**Why this priority**: Core of the feature (edge handles).

**Independent Test**: For random start/end handle drags, the edit keeps each note's opposite edge exactly where it was
and every resulting length is at least one tick.

**Acceptance Scenarios**:

1. **Given** a note at tick 480 length 480, **When** its start handle is dragged to tick 720 (snap off), **Then** it becomes start 720, length 240, end unchanged.
2. **Given** snapping at 1/16, **When** the end handle is dragged, **Then** the end lands on a 1/16 position and the note is at least one grid step long.
3. **Given** a note narrower than 8 px, **Then** it has no start handle (its end handle and body behave as before) and keyboard start-edge resize is still available.

---

### User Story 3 - Cancel restores the original exactly (Priority: P1)

Pressing Escape, the window losing focus, a song change from elsewhere, a scope change or a tool change during the
drag cancels it: no edit is produced, the song is unchanged (byte-identical) and the selection is the one before the
press.

**Why this priority**: Acceptance criterion "Cancellation restores original".

**Independent Test**: For random drags cancelled at random points, the serialized song after cancellation equals the
one before the press and no edit reaches the edit path.

---

### User Story 4 - Refuse locked notes and non-positive lengths (Priority: P1)

A drag that starts on a locked note or a note of a locked/context track is refused with a message. A drag can never
make a note zero or negative in length (the preview stops at one tick, or one grid step with snapping), and an edit that
would do so is refused by the edit path with its own error code. A lock applied between press and release refuses the
edit on release; the song is unchanged.

**Why this priority**: Acceptance criterion "lock/negative duration refused".

**Independent Test**: Randomized: no applied edit ever changes a locked note or track, and no applied edit ever leaves a
note with length below one tick; directly constructed edits that would are refused with the documented codes.

---

### User Story 5 - Keyboard equivalents (Priority: P2)

Keyboard users can change the selection's start edge and end edge by one grid step (one beat without snapping) as one
undoable edit per key press, with the same refusals.

**Why this priority**: Keyboard and mouse equivalence (Round 3 accessibility decisions).

**Independent Test**: Each key press yields exactly one edit equal to the matching handle drag of one grid step.

### Edge Cases

- A drag under the drag threshold (3 px) is a click: no edit.
- A drag that returns to its starting point: no edit (no-op).
- Moving at the song boundaries (tick 0, pitch 0/127, end of the tick domain): the preview clamps; no edit leaves the range.
- Start handle dragged past the end: the preview stops at one tick (one grid step with snapping) before the end.
- Notes of different lengths in the selection: the resize stops when the shortest selected note reaches the minimum.
- Multi-track edit mode: the same rules; multi-track confirmation (MG-414) still applies to edits touching several tracks.
- Overlapping notes (MG-415): an ambiguous press opens the pick list and never starts a drag.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While a move drag is in progress and the constrain modifier is held, the preview and resulting edit MUST change only the axis with the larger pointer displacement in pixels since the press (ties: time); releasing the modifier MUST restore the free move from the same total displacement.
- **FR-002**: Editable notes at least 8 px wide MUST offer a start handle and an end handle (4 px each) at their edges; narrower notes MUST keep the existing behaviour (end handle of up to half their width, otherwise body).
- **FR-003**: An end-handle drag MUST change length with the start fixed; a start-handle drag MUST change start and length with the end fixed; the whole selection MUST change by the same amount; with snapping the dragged edge of the pressed note MUST land on the grid.
- **FR-004**: The preview MUST NOT modify the song; it MUST show each affected note's target rectangle and a status text naming the operation, note count and amounts.
- **FR-005**: Release after a real drag MUST produce exactly one edit through the edit path (one undo step; one workspace version in workspace mode); a release that changes nothing MUST produce none.
- **FR-006**: Escape, focus loss, a scope change, a tool change or a song change during the drag MUST cancel it with no edit, leaving the song identical and the selection as before the press.
- **FR-007**: Drags MUST be refused on locked notes, locked tracks and context (ghost) tracks; a lock applied before release MUST refuse the edit when it is applied.
- **FR-008**: No preview or edit MAY leave a note with a length below one tick; the edit path MUST refuse such an edit with the code pianoroll.edit_nonpositive_length, the song unchanged.
- **FR-009**: Keyboard commands MUST change the selection's start edge and end edge by one grid step (one beat without snapping) in either direction, one edit per press, with the same refusals as dragging.

### Non-functional Requirements

- **NFR-001**: Gesture, constraint, handle and validation logic MUST be Qt-free core logic; the widget only forwards input, draws the preview and shows the status.
- **NFR-002**: No write per pointer event; no network, no new persistence.
- **NFR-003**: Existing move, resize-end, snapping, selection, overlap and draw behaviour MUST stay unchanged when the new modifier and handle are not used.

### Non-goals

- Copy-drag duplication (MG-422), velocity editing (MG-423), audition during drags, slip/stretch of note contents, ripple edits, per-note independent resize amounts.

### Error states

- pianoroll.note_locked, pianoroll.ghost_not_editable, pianoroll.no_edit_scope (refused at press); pianoroll.track_locked, pianoroll.note_locked, pianoroll.scope_changed, pianoroll.note_missing (refused at apply); pianoroll.edit_nonpositive_length (new); pianoroll.edit_out_of_range (other ranges).

### Data ownership

- Notes belong to the song and change only through the edit sink (StudioDocument undo path; one workspace version in workspace mode). Drag, handle and constraint state is transient view state. Only the musician's own gestures and keys produce these edits; nothing is moved or resized automatically.

### Key Entities

- **Drag preview**: operation (move, resize end, resize start), deltas, constrained axis, affected note IDs.
- **Edit**: one move, end resize or start resize of the selected note IDs by one shared amount.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 2,000 random cancelled drags, 100% leave the song byte-identical and the selection equal to the pre-press selection, with 0 edits produced.
- **SC-002**: Over at least 2,000 random drags, 0 applied edits change a locked note or track and 0 leave a note shorter than one tick.
- **SC-003**: 100% of constrained drags change exactly one axis; 100% of start-handle resizes keep every note's end fixed.
- **SC-004**: Every completed drag produces at most one undo step and undo restores the song byte-identically.

## Assumptions

- Constrain modifier is Shift held during the drag (Shift at press keeps its MG-419 meaning, add to selection); conventions per sources in range S610..S619.
- Handle width: up to 4 px per edge; a note needs at least 8 px for a start handle (narrower notes keep the pre-existing end-handle rule).
- Keyboard: Alt+Shift+Left/Right moves the end edge, Alt+Ctrl+Left/Right moves the start edge, by one grid step.
- Behaviour change accepted by FR-002: on notes at least 8 px wide the first 4 px are now the start handle (a press there used to start a move). Two MG-417 tests that pressed 2 px inside a note's start to move it now press 6 px inside (body); their expectations are unchanged.
