# Feature Specification: See a crescendo before it is applied

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1556: A crescendo over notes of uneven length shows the exact new velocity of each note before it is applied; one undo restores all.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: What is built already? → A: Drawing a ramp with Shift and the mouse shows outlines, without numbers. The key R applies at once.
- Q: How does a person without a mouse see it first? → A: The key E shows the ramp, Enter applies it, Escape drops it. R stays as it is.
- Q: When is a ramp drawn with the mouse applied? → A: When the button is released, as today. The numbers stand beside the notes until then; Escape drops it.
- Q: Is the length of a note part of the ramp? → A: No. The value follows the time at which the note starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know the numbers first (Priority: P1)

A musician draws a crescendo and reads the old and the new value of each note before letting go.

**Why this priority**: a ramp that is applied blindly needs several undos.

**Independent Test**: preview, compare with the applied values, undo once.

**Acceptance Scenarios**:

1. **Given** selected notes of uneven length, **When** a ramp is drawn or shown with E, **Then** old and new velocity of each note that changes can be read and the song is unchanged.
2. **Given** a shown ramp, **When** it is applied, **Then** every note has exactly the shown value.
3. **Given** an applied ramp, **When** undo is used once, **Then** all old values are back.

### Edge Cases

- Nothing changes: the lane says so and no undo step is made.
- Nothing is selected: the lane says that nothing is selected.
- The notes lie on several tracks: the roll asks for one more confirmation before it applies the ramp, as for every edit of several tracks.
- The selection or the song changes, or the lane is hidden, while a ramp is shown: the ramp is dropped. It stays when only the keyboard focus moves away.
- Two bars are too close for numbers: the second number is left out in the drawing but stays in the list for screen readers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a ramp is applied the velocity lane MUST show the old and new value of each note that changes.
- **FR-002**: The applied values MUST equal the shown ones.
- **FR-003**: One undo MUST restore all values.
- **FR-004**: Showing a ramp MUST NOT change the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Shown and applied values are equal for 100 % of the notes.
- **SC-002**: One undo step per ramp.

## Assumptions

- The lane is shown with the Professional level, as today.
