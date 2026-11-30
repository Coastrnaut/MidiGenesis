# Feature Specification: MG-041 Drum engine

**Feature Branch**: `main` (spec directory `041-mg-041-drum-engine`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-041 Drum engine: Generate kick/snare/hat patterns, fills, ghost notes and velocity accents. Acceptance: GM drum mapping, transition fills and no stuck notes."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which drum map? → A: General MIDI percussion keys (kick 36, snare 38, clap 39, hats 42/44/46, toms 45/47/50, crash 49, ride 51).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Drum patterns with fills (Priority: P1)

Six drum styles generate kick/snare/hat patterns with ghost notes, accents and tom fills at transitions.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: All styles: GM keys only, short positive durations, fill in final bar; four-on-floor has ≥8 beat kicks in 2 bars; unknown style refused.

**Acceptance Scenarios**:

1. **Given** four_on_floor, **When** 2 bars generated, **Then** kicks on every beat

### Edge Cases

- Durations are 60 ticks (no stuck notes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Patterns MUST use GM percussion keys on the drum channel.
- **FR-002**: Fills MUST occupy the end of the final bar when requested.
- **FR-003**: Notes MUST have short positive durations.
- **FR-004**: Unknown styles MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6/6 styles valid.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
