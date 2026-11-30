# Feature Specification: MG-048 Transitions

**Feature Branch**: `main` (spec directory `048-mg-048-transitions`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-048 Transitions: Generate fills, pickups, risers as symbolic notes, harmonic bridges and texture changes. Acceptance: Boundary tests check duration and no events outside allowed window."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Transition kinds? → A: fill, pickup, riser, harmonic bridge (V7 of next key); window in beats before the boundary.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bounded transitions (Priority: P1)

Transitions generate events only inside the allowed window before a boundary.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: 4 kinds: all notes inside the window; unknown kind refused.

**Acceptance Scenarios**:

1. **Given** a riser before bar 8, **When** generated, **Then** no event outside the window

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Transitions MUST stay inside their window.
- **FR-002**: Bridges MUST target the next key's dominant.
- **FR-003**: Unknown kinds MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4/4 kinds bounded.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
