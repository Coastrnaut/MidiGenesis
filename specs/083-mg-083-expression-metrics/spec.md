# Feature Specification: MG-083 Expression metrics

**Feature Branch**: `main` (spec directory `083-mg-083-expression-metrics`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-083 Expression metrics: Analyze articulation, velocity, timing and dynamic arc. Acceptance: Flat and expressive fixtures distinguished; genre weights configurable."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Genre weighting? → A: Weight profiles per genre (e.g. jazz weights microtiming).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Expression metrics (Priority: P1)

Velocity range, phrase arc, microtiming, articulation variety and dynamic arc fit distinguish flat from expressive performances.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Expressive fixture beats flat on range, articulation and microtiming; jazz profile includes microtiming.

**Acceptance Scenarios**:

1. **Given** flat velocities, **When** measured, **Then** range near zero

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expression metrics MUST distinguish flat and expressive fixtures.
- **FR-002**: Weights MUST be configurable per genre.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 orderings correct.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
