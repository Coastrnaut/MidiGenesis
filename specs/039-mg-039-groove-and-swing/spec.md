# Feature Specification: MG-039 Groove and swing

**Feature Branch**: `main` (spec directory `039-mg-039-groove-and-swing`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-039 Groove and swing: Implement groove templates, swing subdivisions and accents. Acceptance: Measure timing offsets, preserve boundaries and allow straight timing."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What is 'swing' exactly? → A: Off-beat delayed by offset × step (2:1 triplet = 1/3 of an eighth-note step); amount 0 is identity.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Groove and swing (Priority: P1)

Groove templates shift grid positions and accent velocities without crossing bar lines; straight timing remains available.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Straight and amount 0 are identity; swing delays only off-beats to 320 ticks; bar boundaries respected.

**Acceptance Scenarios**:

1. **Given** swing_8th at full amount, **When** applied to eighths, **Then** off-beats land at 2/3 of the beat

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At least five groove templates MUST exist.
- **FR-002**: Offsets MUST be bounded to the bar.
- **FR-003**: Straight timing and zero amount MUST be identity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 templates.
- **SC-002**: Identity verified.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
