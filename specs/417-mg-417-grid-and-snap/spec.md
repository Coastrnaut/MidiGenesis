# Feature Specification: MG-417 Grid and snap

**Feature Branch**: `worktree-agent-ac7c9ba5d07f9f204` (spec directory `417-mg-417-grid-and-snap`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-417 Grid and snap: Beat/bar/tuplet subdivisions, variable meter, snap override and quantize preview. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Exact tick positions; no snapping drift. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll draws bar and beat lines from the song's meter (MG-408) but edits move notes by raw
pointer distance. This feature adds a selectable musical grid (bars, beats, note values, dotted values and tuplets)
that restarts at every bar of a variable meter, snaps note moves, resizes and keyboard nudges to it, lets the musician
bypass snapping for one gesture, and previews a quantize before applying it as one undoable edit.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which note does a multi-note drag snap? → A: The pressed note (the one under the pointer); the whole selection moves by the same delta, so relative timing inside the selection is preserved (other notes may stay off the grid; quantize puts them on it).
- Q: How is "exact tick positions" demonstrated independently? → A: A test-local oracle enumerates positions from the definition (bar start + floor(k x numerator / denominator) per bar, from the meter map) and the check compares every position and every tick of 8 mixed-meter bars (floor, next, nearest, idempotence) for 18 divisions.
- Q: How is quantize represented in the edit path? → A: A new edit kind that sets each target note's start and length to explicit values (one value pair per target) validated and applied all-or-nothing like the other kinds; labelled "Quantize N notes" in undo.
- Q: Does quantize preview move anything on screen? → A: It draws dashed outlines at the new positions (overlay, read-only) plus the summary text; nothing changes until Apply; any song change discards the preview.
- Q: Are grid settings saved? → A: No; view state for the session (default 1/16, snap on). Durable view preferences are a later workspace concern.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edits land exactly on the grid (Priority: P1)

The musician chooses a grid value (for example 1/16, 1/8 triplet or Beat) and drags a note. When released, the note's
start (or its end, when resizing) lies exactly on a grid position, no matter how much the pointer wandered during the
drag. In a 7/8 bar the grid restarts at the bar line, so every bar starts on the grid.

**Why this priority**: Acceptance criterion: exact tick positions.

**Independent Test**: For every supported division and a song with changing meters, every grid position equals an
independently computed exact position; snapping any tick returns the nearest such position; a snapped drag puts the
pressed note on the position nearest to start + total displacement.

**Acceptance Scenarios**:

1. **Given** grid 1/16 at 480 ticks per quarter, **When** a note starting at tick 130 is dragged by 400 ticks, **Then** it starts at tick 480 (nearest 1/16 to 530).
2. **Given** grid 1/16 7:4 (septuplet), **When** positions are listed, **Then** they are 0, 68, 137, 205, 274, 342, 411, 480 inside each beat-aligned group (exact floors of multiples of 480/7) and never accumulate rounding.
3. **Given** a 7/8 bar after a 4/4 bar, **When** the quarter grid is shown, **Then** the 7/8 bar's lines are at its start and every 480 ticks after it, and the next bar starts on the grid again.
4. **Given** a note resized, **When** released, **Then** its end lies on the grid and the note is at least one grid step long.

---

### User Story 2 - No drift, ever (Priority: P1)

Snapping a note that already sits on the grid leaves it unchanged; moving a note forward and back by grid steps returns
it to exactly where it was; many small pointer movements during one drag produce the same result as one large one.

**Why this priority**: Acceptance criterion: no snapping drift.

**Independent Test**: Snap is idempotent for every tick; 10,000 forward/back grid steps return to the start; 2,000
intermediate moves in one drag give the same edit as the final displacement alone.

**Acceptance Scenarios**:

1. **Given** a note on the grid, **When** it is snapped again, **Then** nothing changes.
2. **Given** a note nudged one grid position right and then left, **Then** it is back at its original tick.

---

### User Story 3 - Bypass snapping for one gesture (Priority: P2)

Holding Alt while dragging moves the note freely (or, when snapping is switched off, snaps for that gesture only).
Snapping can be switched on and off; the current grid value and state are shown as text.

**Why this priority**: Fine placement without changing settings.

**Independent Test**: With Alt held the drag delta equals the raw pointer delta; when released, snapping resumes.

---

### User Story 4 - Preview a quantize before applying it (Priority: P2)

The musician selects notes and asks to quantize them (starts, optionally ends, strength 1-100%). The roll shows where
each note would move (outlines) and a summary ("3 notes move, 1 already on the grid") without changing the song. The
musician applies it (one undo step) or cancels.

**Why this priority**: Quantize is requested by scope; preview prevents surprises.

**Independent Test**: The preview lists exactly the notes that would change with their new times; the song is
unchanged until applied; applying gives one undoable edit equal to the preview; locked or stale notes refuse the whole
edit.

### Edge Cases

- Tuplet steps that are not whole ticks (e.g. 1/16 7:4 at 480 PPQ): positions are exact floors of the rational value, computed from their index.
- Grid finer than the note's length when shrinking: the note keeps at least one grid step.
- Bars shorter than the grid step (5/16 bar with a quarter grid): the bar start and the next bar start are the positions.
- Very small PPQ where a step is under one tick: positions may coincide; no errors.
- Grid lines denser than the display can show: sub-beat lines are omitted (bars and beats remain), reported as omitted.
- Quantize with nothing selected: refused with a message; quantize of locked notes: refused as a whole.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The musician MUST be able to choose a grid division: Bar, Beat (the meter's denominator note), or a note value 1/1..1/64 optionally dotted or as a tuplet n:m (n, m in 1..15).
- **FR-002**: Grid positions MUST restart at every bar start of the song's (variable) meter; every bar start MUST be a grid position.
- **FR-003**: Each grid position MUST be the bar start plus the floor of index x exact step (a rational number of ticks); positions MUST NOT be obtained by repeated addition.
- **FR-004**: Snapping MUST choose the nearest grid position (ties go to the earlier one) and MUST be idempotent.
- **FR-005**: With snapping active, a drag MUST place the pressed note's start (move) or end (resize) on the grid position nearest to its original value plus the total pointer displacement; resize keeps at least one grid step.
- **FR-006**: Keyboard nudge left/right MUST move the selection by one grid position of the first selected note when snapping is active (one beat otherwise, as before).
- **FR-007**: Snapping MUST be switchable on/off, and a held override modifier (Alt) MUST invert it for the current gesture only.
- **FR-008**: The roll MUST draw division lines between beat lines when they are at least 4 pixels apart and omit them otherwise.
- **FR-009**: Quantize preview MUST list, for the chosen targets, exactly the notes that would change (old/new start and length), count unchanged notes, and change nothing.
- **FR-010**: Applying a quantize preview MUST produce one edit through the existing edit path (scope, locks, stale-target checks; all-or-nothing; one undo step).
- **FR-011**: The current grid, snap state and any active preview MUST be described as text (accessible description), not by drawing alone.

### Non-functional Requirements

- **NFR-001**: Grid, snap and quantize logic MUST be Qt-free core logic with integer arithmetic only.
- **NFR-002**: Drawing division lines MUST be bounded by the viewport width.
- **NFR-003**: No network, no file writes; grid and snap settings are view state.

### Non-goals

- Swing, groove templates, quantize range/catch window, magnet snapping that keeps the original offset, snapping to other notes or markers, saving grid settings in the song.

### Error states

- pianoroll.grid_bad_division (unsupported value or tuplet), pianoroll.quantize_bad_strength, pianoroll.empty_selection, and the existing edit errors (pianoroll.note_locked, pianoroll.note_missing, pianoroll.scope_changed, pianoroll.edit_out_of_range, pianoroll.edit_noop).

### Data ownership

- Grid division, snap state and quantize options are view state of the roll; only an applied quantize or edit changes the song, through the EditSink (StudioDocument undo path until MG-327).

### Key Entities

- **Grid division**: kind, note value, dotted, tuplet n:m; label text.
- **Snap settings**: enabled, division; override held.
- **Quantize options**: division, starts, ends, strength.
- **Quantize preview**: per-note old/new start and length; unchanged count; summary.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of grid positions for at least 18 divisions over 8 bars of mixed meters equal the independent exact oracle; every tick of those bars snaps to the oracle's nearest position.
- **SC-002**: 0 drift: snap is idempotent for every tick checked; 10,000 forward/back grid steps return to the start; 2,000 intermediate drag moves do not change the result.
- **SC-003**: Quantize preview changes the song 0 times; applying it equals the preview and undoes to a byte-identical song.

## Assumptions

- Absolute snapping (nearest grid position) is chosen over offset-keeping magnet snapping for exactness and predictability (S562 documents both).
- Default grid 1/16. The core default is snapping on; the layered roll widget starts with snapping off until its host
  (the Edit workspace) turns it on, so the existing (MG-413..MG-415) editing behaviour and tests are unchanged; Alt is
  the override modifier and then turns snapping on for one gesture (S562). Recorded during implementation.
- Sources: S562, S563 (range S560..S569).
