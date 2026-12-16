# Feature Specification: Exact values, a way back, and a snap switch

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1566: Set a velocity on a selection, go back through zoom levels, a snap switch for all gestures, a picker for overlapping notes, distinct commands for range and jump, steady trackpad zoom, reasons in the preview.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: What is built already? → A: The picker for overlapping notes, zoom under the pointer, and Alt to turn snapping round for one gesture.
- Q: What is a step back in zoom? → A: One zoom command or one notch of the wheel. The last 50 are kept, until another song is opened or the window closes. Scrolling alone is no step; each step holds the place as well as the zoom.
- Q: What is a respelling here? → A: Notes hold a key number and no letter name, so a respelling never changes a note. A note whose MIDI stays the same is counted as unchanged, never listed as a move.
- Q: Does "Move notes to the grid" need the switch? → A: No. It is asked for, shows its moves first and works with the switch off.
- Q: Where is the switch? → A: In the bar above the roll, as a button that stays pressed while snapping is on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Say the value (Priority: P1)

A musician gives a whole selection velocity 90.

**Why this priority**: relative steps never reach an exact even value.

**Independent Test**: set a value on notes with different values.

**Acceptance Scenarios**:

1. **Given** notes with velocities 40, 70 and 100, **When** 90 is set, **Then** all three have 90 and one undo brings the old values back.

### User Story 2 - Go back (Priority: P2)

A musician zooms in three times and returns step by step.

**Why this priority**: one wrong zoom otherwise loses the place.

**Independent Test**: three zooms, three steps back.

**Acceptance Scenarios**:

1. **Given** the view of the whole song, **When** the musician zooms three times and goes back three times, **Then** the view of the whole song is there again.
2. **Given** a movement on a trackpad in small steps, **When** it zooms beside a tempo change, **Then** the place under the pointer stays within one pixel.

### User Story 3 - Nothing happens unasked (Priority: P2)

A musician sees which notes will move and why, and nothing snaps while the switch is off.

**Why this priority**: hidden changes cost trust.

**Independent Test**: switch off, drag, compare.

**Acceptance Scenarios**:

1. **Given** the snap switch is off, **When** notes are drawn, moved or resized, **Then** they stay where the pointer put them.
2. **Given** a shown quantise step, **When** the list is read, **Then** each moving note has a reason, and notes that stay are not listed as moves.
3. **Given** overlapping notes, **When** the picker is cancelled, **Then** song and selection are unchanged.
4. **Given** a time range, **When** the view or the playhead jumps, **Then** the range is unchanged, and extending it moves no playhead.

### Edge Cases

- A value outside 1 to 127 is refused. Without a selection the command cannot be chosen.
- All selected notes have the value already: the roll says so and makes no undo step.
- The notes lie on several tracks: the roll asks for one more confirmation first, as for every edit of several tracks.
- Going back without a step says so.
- Drum rows were folded or unfolded meanwhile: the step back changes the time only; row height and vertical place stay.
- The window was resized meanwhile: the step back keeps the present size.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Extending the time range and jumping MUST be different commands.
- **FR-002**: Cancelling the picker MUST leave song and selection unchanged.
- **FR-003**: Setting a velocity MUST give each selected note exactly that value, as one undo step.
- **FR-004**: Going back MUST return through earlier zoom levels one by one.
- **FR-005**: The snap switch MUST act on drawing, moving and resizing.
- **FR-006**: Zooming in small steps MUST keep the time under the pointer within one pixel.
- **FR-007**: The preview of a quantise step MUST list each moving note with its reason and MUST NOT list unchanged notes as moves.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All selected notes have the set value.
- **SC-002**: Three steps back give exactly the view before three zooms.

## Assumptions

- Section jump is done with the bars and the timeline, not with the keys of the roll.
