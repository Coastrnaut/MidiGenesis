# Feature Specification: MG-036 Constrained melody search

**Feature Branch**: `main` (spec directory `036-mg-036-constrained-melody-search`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-036 Constrained melody search: Use beam/backtracking or bounded weighted search over notes and harmony. Acceptance: Find valid solution for feasible fixtures and return typed failure for impossible inputs."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Search method? → A: Beam search (width 32) with leap, range, strong-beat chord-tone and final pitch constraints.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Constraint-satisfying melodies (Priority: P1)

A bounded search finds melodies satisfying range, leap, harmony and ending constraints or returns a typed failure.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Feasible fixture satisfies all constraints; impossible range returns search.infeasible.

**Acceptance Scenarios**:

1. **Given** an empty candidate range, **When** searched, **Then** search.infeasible

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Search MUST be bounded by beam width.
- **FR-002**: All hard constraints MUST hold in the result.
- **FR-003**: Impossible inputs MUST return a typed failure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% constraints satisfied.
- **SC-002**: Typed failure verified.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
