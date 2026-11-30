# Feature Specification: MG-110 Piano roll

**Feature Branch**: `main` (spec directory `110-mg-110-piano-roll`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-110 Piano roll: Implement note create/move/resize/delete, snap, velocity editing and undo. Acceptance: UI edits exact ticks and preserve locked notes; keyboard operation tested."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Lock semantics? → A: Locked notes and locked tracks are immutable to every edit operation; attempts return an error and leave the score unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Piano roll (Priority: P1)

Notes are added, moved, resized, deleted and quantized with exact ticks via mouse and keyboard; locked notes are preserved.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: test_edit + pianoRollEditsAndLocks: exact tick edits; locked notes untouched; keyboard nudge/delete work; undo restores.

**Acceptance Scenarios**:

1. **Given** a locked note, **When** it is dragged, **Then** it stays at its original tick

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Edits MUST use exact integer ticks.
- **FR-002**: Locked notes MUST NOT change.
- **FR-003**: All edits MUST be keyboard operable and undoable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Locked notes byte-identical after edits.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
