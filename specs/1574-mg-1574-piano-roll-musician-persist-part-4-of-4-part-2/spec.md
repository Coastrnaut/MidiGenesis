# Feature Specification: Edit all tracks for a moment

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1574: A temporary edit scope ends when it is let go and the earlier scope is back.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which key? → A: None. A button in the bar above the roll, so no present key changes.
- Q: How is it let go? → A: Held with mouse or Space for at least 400 ms: on release. A shorter click keeps it until one edit is done, the button is clicked again or Escape is pressed, because a mouse cannot hold the button and drag a note.
- Q: How wide is it? → A: All visible tracks that may be edited and are not locked. Editing several tracks at once still asks for Enter first, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fix one note in another track (Priority: P1)

A musician holds the button, corrects a note of the bass while the piano is active, and is back in the piano.

**Why this priority**: a scope that stays wide changes the wrong track later.

**Independent Test**: widen, edit, read the scope.

**Acceptance Scenarios**:

1. **Given** only the active track can be edited, **When** the button is held, **Then** notes of all visible tracks can be chosen, and after the release only the active track again.
2. **Given** a short click, **When** one edit is done, **Then** the earlier scope is back.

### Edge Cases

- The scope is changed by another command meanwhile: that choice stays and the moment ends.
- A refused edit does not end a clicked scope, so the musician can try again.
- A curve drawn in the controller lane counts as an edit. Undo and redo do not.
- Another song is opened: the moment ends.
- Another track becomes active meanwhile: the moment goes on, and afterwards only that track can be edited.
- Tracks or bars are isolated: what is hidden by that stays out as well.
- Notes of other tracks leave the selection when the scope ends.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST offer a wider edit scope that lasts only while it is held or for one edit.
- **FR-002**: When it ends, mode, chosen tracks and confirmation MUST be as before.
- **FR-003**: Locked and hidden tracks MUST stay out.
- **FR-004**: It MUST NOT change the song by itself.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After release or one edit the scope equals the one before, in every checked mode.

## Assumptions

- The present choice of several tracks stays as it is.
