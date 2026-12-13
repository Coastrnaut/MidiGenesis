# Feature Specification: Only the drum rows in use

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1503: Show only the drum rows that are used, with their note numbers; a row that is not used can be added.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Is it on by default? → A: No. It is a view setting, switched on in the menu of the roll, and never saved in the song.
- Q: Which rows count as used? → A: Every row with a note of the active drum track, and of other visible drum tracks.
- Q: What about notes of other instruments? → A: Notes on hidden rows are not drawn while the view is folded; the mode text says that rows are hidden.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find my drums at a glance (Priority: P1)

A musician folds the drum view and sees kick, snare and hat directly under each other, each with its number.

**Why this priority**: drum tracks use few of 128 rows.

**Independent Test**: fold a drum track with four sounds and count the rows.

**Acceptance Scenarios**:

1. **Given** a drum track with notes on four keys, **When** the view is folded, **Then** four rows are shown, highest key on top, each with number and name.
2. **Given** the folded view, **When** the musician adds the row of an unused drum, **Then** it is shown at its place and a note can be drawn there.
3. **Given** the folded view, **When** it is unfolded or another instrument becomes active, **Then** all rows are shown as before.

### Edge Cases

- The drum track is empty and no row was added: all rows are shown.
- A note moves to a hidden row with the keyboard: the row becomes used and is shown.
- Notes are dragged over folded rows: the dragged note goes to the row under the pointer and the others move by the same number of keys.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST offer a folded view of a percussion track that shows only used and added rows, highest key on top.
- **FR-002**: Each row of the folded view MUST show its note number and, when there is one, its drum name.
- **FR-003**: The musician MUST be able to add a row that is not used.
- **FR-004**: Folding MUST NOT change the song, and the view MUST be as before when it ends.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A track with four sounds shows four rows.
- **SC-002**: 0 bytes of the song change by folding, adding a row and unfolding.

## Assumptions

- Rows follow the General MIDI drum names that the roll shows today.
