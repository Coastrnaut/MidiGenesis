# Feature Specification: MG-122 Session resilience

**Feature Branch**: `main` (spec directory `122-mg-122-session-resilience`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-122 Session resilience: Implement autosave, undo/redo history, crash recovery and safe shutdown. Acceptance: Forced interruption recovery and invalid project handling."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Recovery? → A: Autosave to a recovery journal; on next launch a decider offers restore; invalid project files show an error and keep the current document.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Session resilience (Priority: P1)

Forced interruption is recovered from autosave; invalid projects are rejected safely.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: sessionResilience: autosave, simulated crash, recovery restores tracks; corrupt file refused without losing the open document.

**Acceptance Scenarios**:

1. **Given** a corrupt .mgproj, **When** opened, **Then** an error is shown and the document is unchanged

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Autosave MUST allow recovery after interruption.
- **FR-002**: Invalid projects MUST be rejected without data loss.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Recovery restores content.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
