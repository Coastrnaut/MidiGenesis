# Feature Specification: MG-038 Euclidean rhythm

**Feature Branch**: `main` (spec directory `038-mg-038-euclidean-rhythm`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-038 Euclidean rhythm: Generate evenly distributed pulses with rotation and accent. Acceptance: Validate pulse count, cyclic rotation and canonical small examples."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which reference? → A: Toussaint (2005) Euclidean rhythm table, compared up to rotation (maximally even necklaces).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Evenly distributed pulses (Priority: P1)

Euclidean patterns distribute k pulses over n steps maximally evenly with rotation and accent support.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: 18 Toussaint fixtures equal up to rotation, pulse counts exact, evenness ≤1, rotation exact; independent oracle tests/oracles/euclid_oracle.py.

**Acceptance Scenarios**:

1. **Given** E(3,8), **When** generated, **Then** x..x..x.
2. **Given** E(3,8) rotated by 1, **When** generated, **Then** .x..x..x

### Edge Cases

- k=0 and k≥n handled.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Patterns MUST contain exactly k pulses maximally evenly spaced.
- **FR-002**: Rotation MUST shift cyclically.
- **FR-003**: Patterns MUST start on a pulse at rotation 0.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 18/18 fixtures.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
