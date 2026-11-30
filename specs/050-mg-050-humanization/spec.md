# Feature Specification: MG-050 Humanization

**Feature Branch**: `main` (spec directory `050-mg-050-humanization`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-050 Humanization: Apply correlated microtiming, velocity, gate and phrase-level dynamics, not arbitrary jitter. Acceptance: Bounded offsets preserve ordering and repeatability; zero setting is identity."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Model of humanization? → A: AR(1) correlated timing (φ=0.7), phrase-arc velocity, gate scaling; bounded; zero options = identity.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Musical humanization (Priority: P1)

Correlated microtiming, velocity arcs and gate changes stay bounded, keep order and repeat for a seed.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Zero = identity; deterministic; offsets ≤ max; order kept; correlation check.

**Acceptance Scenarios**:

1. **Given** all amounts zero, **When** humanized, **Then** notes unchanged

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Offsets MUST be bounded and correlated, not independent jitter.
- **FR-002**: Note order MUST be preserved.
- **FR-003**: Zero settings MUST be identity.
- **FR-004**: Results MUST be reproducible.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Identity and determinism verified.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
