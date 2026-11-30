# Feature Specification: MG-043 Arpeggiator

**Feature Branch**: `main` (spec directory `043-mg-043-arpeggiator`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-043 Arpeggiator: Ascending/descending/up-down/random and evolving chord-tone patterns. Acceptance: Exact event order, gate and cycle duration fixtures."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Gate range? → A: (0, 1] of the step; outside is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Arpeggiator (Priority: P1)

Up, down, up-down, down-up, converge, diverge, random and evolving patterns produce exact event order, gate and cycle duration.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Exact pitch order for up/updown/down; step 240; gate 0.5 → 120 ticks; all patterns run; invalid gate refused.

**Acceptance Scenarios**:

1. **Given** C major, up, 8ths, **When** arpeggiated, **Then** 60 64 67 repeating every 240 ticks

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Patterns MUST produce deterministic exact orders.
- **FR-002**: Gate MUST scale durations.
- **FR-003**: Chord changes MUST update tones at the step where they occur.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 exact-order fixtures.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
