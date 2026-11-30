# Feature Specification: MG-046 Orchestration

**Feature Branch**: `main` (spec directory `046-mg-046-orchestration`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-046 Orchestration: Assign roles to instruments, doubling, registers and density budgets. Acceptance: Multitrack fixtures avoid clashes under enabled rules and preserve roles."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Clash definition? → A: Same pitch, overlapping time, different non-drum tracks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Orchestration without clashes (Priority: P1)

Roles get register lanes and density budgets; lower-priority tracks move by octave to avoid unison clashes; doubling creates new tracks.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: 8 clashes resolved to 0; roles preserved; locked notes untouched; doubling an octave down.

**Acceptance Scenarios**:

1. **Given** lead and pad on the same notes, **When** orchestrated, **Then** 0 clashes

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each role MUST have a register lane and density budget.
- **FR-002**: Clashes MUST be resolved by octave moves within lanes.
- **FR-003**: Locked notes MUST never change.
- **FR-004**: Doubling MUST create new IDs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 clashes after orchestration.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
