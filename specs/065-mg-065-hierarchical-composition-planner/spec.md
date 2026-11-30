# Feature Specification: MG-065 Hierarchical composition planner

**Feature Branch**: `main` (spec directory `065-mg-065-hierarchical-composition-planner`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-065 Hierarchical composition planner: Generate form, harmonic map, themes, section energy and track plans then phrase requests. Acceptance: Five-minute plan has exact duration within one measure and recurring motif references."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Duration accuracy? → A: Total bars chosen so duration is within one measure of the request.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hierarchical composition planner (Priority: P1)

Constraints produce a plan with form, energies, themes and track plans, then phrase requests; the plan drives the song engine.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Five-minute plan within one measure and composes; 45 s ambient within one bar; explicit tempo preserved; phrase requests valid.

**Acceptance Scenarios**:

1. **Given** 5 minutes at 128 BPM, **When** planned, **Then** 160 bars

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Planned duration MUST be within one measure of the request.
- **FR-002**: Plans MUST include recurring theme references.
- **FR-003**: Plans MUST convert to a valid compose request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 300 s ± 1 bar.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
