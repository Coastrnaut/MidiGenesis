# Feature Specification: MG-033 Motif transformation

**Feature Branch**: `main` (spec directory `033-mg-033-motif-transformation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-033 Motif transformation: Implement inversion, retrograde, augmentation, diminution, transposition and sequence. Acceptance: Transform fixtures preserve defined interval/rhythm relationships."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is inexact diminution allowed? → A: No: durations not divisible by the factor are rejected.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Classical motif transformations (Priority: P1)

Inversion, retrograde, augmentation, diminution, transposition and sequence preserve the defined interval and rhythm relationships.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Inverted intervals negated; retrograde reversed; augmentation scales durations and keeps intervals; sequence repeats shifted.

**Acceptance Scenarios**:

1. **Given** a motif, **When** inverted, **Then** every interval is negated
2. **Given** an odd duration, **When** diminished by 2, **Then** rejected

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each transformation MUST preserve its defining invariant.
- **FR-002**: Inexact diminution MUST be rejected.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6/6 transformations verified.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
