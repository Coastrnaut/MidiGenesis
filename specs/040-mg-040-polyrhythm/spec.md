# Feature Specification: MG-040 Polyrhythm

**Feature Branch**: `main` (spec directory `040-mg-040-polyrhythm`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-040 Polyrhythm: Generate independent metric subdivisions and additive meters. Acceptance: Cycle alignment and exact rational timing verified."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Inexact subdivisions? → A: Refused: cycle ticks must divide evenly by each ratio.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Polyrhythm and additive meters (Priority: P1)

Independent pulse layers align at cycle boundaries with exact integer timing; additive groups (2+2+3) produce onsets.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: 3:2 exact onsets; 5:4:3 aligned; 7 over 1920 refused; additive onsets exact.

**Acceptance Scenarios**:

1. **Given** 3 against 2 in 1920 ticks, **When** generated, **Then** onsets 0/640/1280 and 0/960

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Polyrhythm layers MUST have exact integer onsets.
- **FR-002**: Non-divisible cycles MUST be refused.
- **FR-003**: Additive meters MUST produce cumulative onsets and reject non-positive groups.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Exact onsets for all fixtures.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
