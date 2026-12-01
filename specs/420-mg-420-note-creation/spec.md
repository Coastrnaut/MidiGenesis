# Feature Specification: MG-420 Note creation

**Feature Branch**: `worktree-agent-ac7c9ba5d07f9f204` (spec directory `420-mg-420-note-creation`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-420 Note creation: Draw notes with active track, snap, duration and velocity defaults. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No creation on locked tracks; one durable edit on gesture completion. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll can select, move, resize, quantize and navigate notes (MG-413..MG-419) but cannot add
new ones. This feature adds a draw tool: the musician draws a note into the active track at the pointer's pitch,
starting on the grid, with a sensible default length and velocity, and the finished gesture becomes exactly one
undoable edit through the same edit path as every other change.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How does a creation fit the existing edit path, which validates existing note IDs? → A: A new edit kind "create" carries the new notes (track, start, length, pitch, velocity) and no existing targets; validation checks the scope token, that each track exists, is in the scope and unlocked, and the ranges; application allocates stable IDs from the song and inserts in canonical order; one undo step.
- Q: Which track receives the note in multi-track mode? → A: The active track, which must be inside the multi-track scope; otherwise refused (no_edit_scope). A single-track creation needs no multi-track confirmation.
- Q: How is "no creation on locked tracks" demonstrated? → A: Randomized Qt-free driver: random songs, random track/note locks, hidden/non-editable layers, and random draw gestures (with a lock sometimes applied between press and apply); assert that no applied edit adds a note to a locked/hidden/context track and that refusals carry the right code; plus widget tests through StudioDocument.
- Q: What counts as "durable" here? → A: The edit goes through the EditSink (StudioDocument::apply today, the workspace transaction of MG-327 later), which is the project's single durable edit path; this feature adds no other persistence.
- Q: Does drawing select the new note? → A: No (its ID is assigned when applied); the default velocity remembers the drawn note's velocity.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Draw a note (Priority: P1)

With the draw tool on (B toggles it; the mode text says so), the musician clicks on empty space in the roll. A note
appears in the active track at that pitch, starting at the grid position at or before the pointer (snapping on) and
one grid step long (one beat when snapping is off), with the default velocity. Releasing the mouse commits it as one
undoable step.

**Why this priority**: Core of the feature.

**Independent Test**: A click in draw mode produces exactly one edit that adds exactly one note with the expected
track, pitch, start, length and velocity; undo removes it exactly.

**Acceptance Scenarios**:

1. **Given** draw mode, grid 1/16 and snapping on, **When** the musician clicks at tick 530 on pitch 62, **Then** one note is added to the active track at tick 480, length 120, pitch 62, default velocity, as one undo step.
2. **Given** the click moves less than the drag threshold, **Then** the default length is used.
3. **Given** snapping off, **When** the musician clicks at tick 530, **Then** the note starts at 530 and is one beat long.

---

### User Story 2 - Drag to set the length (Priority: P1)

While drawing, dragging right lengthens the note (to the grid with snapping on); the drawn note is only a preview until
release. Escape, losing focus or moving out of the pitch range cancels without adding anything.

**Why this priority**: Acceptance criterion: one durable edit on gesture completion (and none on cancel).

**Independent Test**: Over random draw gestures with many intermediate moves, each completed gesture yields exactly one
creation edit; cancelled gestures yield none; nothing is written while the pointer moves.

---

### User Story 3 - Never draw into a locked or inactive track (Priority: P1)

If the active track is locked, hidden or not editable, the draw tool refuses with a message naming the reason and adds
nothing; notes are never drawn into context (ghost) tracks. A lock applied during the gesture refuses the edit at
release.

**Why this priority**: Acceptance criterion: no creation on locked tracks.

**Independent Test**: For random songs and lock states, no creation edit is ever applied to a locked track, and a
creation edit made before a lock is refused when the track is locked at release.

---

### User Story 4 - Sensible velocity default (Priority: P2)

The default velocity is the velocity of the last note the musician selected or drew in the active track; it starts
at 100. Keyboard users can add a note at the note cursor's next grid position with the same defaults (Ctrl+Enter).

**Why this priority**: Velocity default and keyboard equivalent.

**Independent Test**: After selecting a note of velocity 70, a drawn note has velocity 70; with nothing selected yet it
is 100; Ctrl+Enter adds one note through the same path.

### Edge Cases

- Click on an existing note in draw mode: it is selected/dragged as in select mode (no new note on top).
- Drawing at the end of the tick domain: the length is shortened to fit; never zero length.
- Pitch outside 0..127 (scroll margins): nothing is drawn.
- Multi-track edit mode: notes are drawn into the active track only, which must be in the edit scope.
- Undo after drawing removes exactly the drawn note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST offer a draw tool, toggled by B and by an API, indicated in the mode text and accessible description.
- **FR-002**: In draw mode a press on empty space MUST start a new note in the active track at the pointer's pitch; start = grid position at or before the pointer when snapping is active, the pointer's tick otherwise.
- **FR-003**: Default length MUST be one grid step at the start (snapping active) or one beat (otherwise); dragging right MUST lengthen the note (end snapped to the grid when snapping is active), never below the default.
- **FR-004**: Default velocity MUST be the velocity of the note most recently selected or drawn in the active track, initially 100.
- **FR-005**: Releasing MUST produce exactly one creation edit through the edit sink (one undo step); moving MUST write nothing; Escape, focus loss or leaving the pitch range MUST cancel with no edit.
- **FR-006**: Creation MUST be refused (no edit) when the active track is locked, hidden, not editable, unknown or outside the edit scope; the edit path MUST re-check the track lock when applying.
- **FR-007**: Created notes MUST get new stable IDs from the song and keep the canonical note order.
- **FR-008**: Ctrl+Enter MUST add a note with the defaults at the next grid position after the note cursor (or the view's left edge) at the cursor's pitch (or middle C), through the same path.

### Non-functional Requirements

- **NFR-001**: Draw gesture state and creation validation MUST be Qt-free core logic; the widget only forwards input and draws the preview.
- **NFR-002**: No network, no file writes besides the normal document edit.

### Non-goals

- Pencil drawing of several notes in one stroke, pitch-locked freehand drawing, deleting by clicking in draw mode, drum-step entry, MIDI-keyboard step recording.

### Error states

- pianoroll.no_edit_scope / pianoroll.track_locked (refused before drawing), pianoroll.create_out_of_range, pianoroll.track_missing, and pianoroll.track_locked at apply.

### Data ownership

- The created note belongs to the song and is written only through the edit sink (StudioDocument undo path until MG-327); tool state and defaults are view state.

### Key Entities

- **Draw preview**: track, pitch, start, length, velocity. **Creation edit**: one or more new notes (this feature creates one per gesture).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 2,000 random draw gestures, 100% of completed gestures produce exactly one creation edit with one note and 100% of cancelled gestures produce none.
- **SC-002**: 0 notes are ever created in a locked, hidden or context track across randomized lock states.
- **SC-003**: Undo of a drawn note restores the song byte-identically.

## Assumptions

- Draw-mode conventions from S568 (draw mode toggled by B) and S569 (snapped start, default length and velocity from the last note, drag to set length).
- Sources S568, S569 (range S560..S569).
