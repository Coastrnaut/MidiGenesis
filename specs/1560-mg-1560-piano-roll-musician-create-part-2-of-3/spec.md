# Feature Specification: Time range, swing inside it, and better new notes

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1560: Extend the time selection by grid steps over empty bars; swing only inside the window; a ramp in time order gives a chord one value; a new note takes the length of the note last edited; a moved note sounds with the instrument of the track.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which keys? → A: Shift with an arrow moves notes today and stays so. Ctrl+Alt+Shift with Left or Right, which is free, moves the end of the time range; the menu has the same two commands.
- Q: Where does the range begin, and how long is a step when the grid is off? → A: It begins with the first selected note. Without the grid a step is a quarter note.
- Q: How long does the range stay? → A: Until Escape, a click on empty space, or another song. An edit of the song keeps it.
- Q: What does the time range do? → A: It selects the notes that start in it, limits swing to it, and is what L loops. Escape clears it with the selection.
- Q: Which length does a new note take? → A: That of the note whose length or place was changed last in this view. Until then the grid step, as today. The channel is always that of the track.
- Q: Does a moved note sound by default? → A: No, because it would stop a running playback. The menu switches it on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Select time, not only notes (Priority: P1)

A musician extends the range across four empty bars and loops it.

**Why this priority**: selections that stop at the last note cannot hold a pause.

**Independent Test**: extend over empty bars and read the range.

**Acceptance Scenarios**:

1. **Given** a range that ends at the last note, **When** it is extended by one step, **Then** its end moves by exactly one grid step, also through empty bars.
2. **Given** a range, **When** off-beat eighths are swung, **Then** only notes that start inside it move and the shown count equals the number of changed notes.

### User Story 2 - Ramps that respect chords (Priority: P2)

A musician raises a chord passage evenly, or spreads a strum upwards.

**Why this priority**: both are common and sound different.

**Independent Test**: ramp the same chords in both orders.

**Acceptance Scenarios**:

1. **Given** chords, **When** a ramp follows time, **Then** the notes of a chord get the same value.
2. **Given** chords, **When** a rising ramp follows the order of the notes, **Then** each note of a chord is at least as loud as the one below it.

### User Story 3 - New and moved notes fit (Priority: P2)

A musician resizes one note and draws the next ones in that length, and hears a moved note in the right sound.

**Why this priority**: it saves a correction per note.

**Independent Test**: resize, draw, compare lengths.

**Acceptance Scenarios**:

1. **Given** a note that was resized, **When** a note is drawn with a click, **Then** it has the same length.
2. **Given** sounding moves are on, **When** a note is dragged to another key, **Then** it is heard with the instrument of the active track.

### Edge Cases

- The range would end before it begins: it stays at one step.
- The range reaches the last possible time: it stops there.
- No note is selected and there is no range: the command is refused and says how to set a range.
- The range is changed while moves are shown: Enter applies exactly the moves that are shown.
- Swing of 50 %: off-beats are put on the straight grid.
- Two notes start together with the same key in a note-order ramp: the older note is first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The end of the time range MUST move by one grid step per command, also where no note is.
- **FR-002**: The command MUST work from the keyboard and from a menu, and existing keys MUST stay.
- **FR-003**: Swing MUST move only notes that start inside the range, and the shown count MUST equal the changed notes.
- **FR-004**: A ramp in time order MUST give notes that start together one value; a ramp in note order MUST give each note its own step, the lower note of a chord first.
- **FR-005**: A new note that is drawn with a click or the keyboard MUST take the length of the note whose length or place was changed last in this view; a note drawn by dragging ends where the pointer is.
- **FR-006**: When switched on, a dragged note MUST sound with the instrument of the active track.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Eight steps over two empty 4/4 bars with a quarter grid end exactly two bars later.
- **SC-002**: 0 notes outside the range move.

## Assumptions

- Two criteria of the ledger were merged into others and need nothing of their own.
