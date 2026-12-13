# Feature Specification: Get the last selection back

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1575: An accidental change of the selection can be undone without touching the song.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which command? → A: Its own: Shift+U and a menu entry. Ctrl+Z undoes edits only, as today.
- Q: What is one step? → A: One finished gesture or command. A lasso is one step, also when it first cleared the selection.
- Q: What if notes are gone? → A: Notes that were deleted, locked or left the edit scope are skipped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One wrong click (Priority: P1)

A musician has chosen thirty notes, clicks beside them, and gets the thirty back.

**Why this priority**: choosing them again takes longer than the edit itself.

**Independent Test**: select, click beside, go back.

**Acceptance Scenarios**:

1. **Given** a selection that was replaced or cleared, **When** the command is used, **Then** the earlier selection is back and the song and its undo list are unchanged.
2. **Given** several changes, **When** the command is used again, **Then** it goes further back.

### Edge Cases

- There is no earlier selection: the status text says so.
- All notes of the earlier selection are gone: the step is skipped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST restore the earlier selection with a command of its own.
- **FR-002**: The command MUST NOT change the song or its undo list.
- **FR-003**: Ctrl+Z MUST keep its meaning.
- **FR-004**: Missing, locked and out-of-scope notes MUST be skipped.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 undo steps and 0 bytes of the song change.

## Assumptions

- The last 50 selections are kept while the window is open.
