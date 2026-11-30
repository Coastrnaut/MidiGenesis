# Feature Specification: MG-057 Probability distributions

**Feature Branch**: `main` (spec directory `057-mg-057-probability-distributions`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-057 Probability distributions: Weighted choices, distributions, repetition controls and constrained random walks. Acceptance: Statistical seeded tests and impossible-weight handling."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Impossible weights? → A: Empty, negative, NaN/inf or all-zero weights return typed errors.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Probability tools (Priority: P1)

Weighted choices, distributions, Zipf, constrained random walks and pink noise behave statistically as specified with seeded reproducibility.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: Weighted frequencies within 1.5%; Gaussian/exponential/Poisson moments; Zipf P(1); walk bounds and repetition limit; pink noise range.

**Acceptance Scenarios**:

1. **Given** weights {0,0}, **When** sampled, **Then** typed error

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Distributions MUST match their moments within tolerance on seeded samples.
- **FR-002**: Impossible weights MUST be refused.
- **FR-003**: Walks MUST respect bounds, step size and repetition limits.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 statistical checks pass.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
