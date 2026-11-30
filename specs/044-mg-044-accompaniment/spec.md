# Feature Specification: MG-044 Accompaniment

**Feature Branch**: `main` (spec directory `044-mg-044-accompaniment`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-044 Accompaniment: Generate block chords, broken chords, ostinatos and comping. Acceptance: Track fits meter, chord durations and instrument range."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Do notes sustain across chord changes? → A: No: notes are clipped at the chord boundary.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accompaniment patterns (Priority: P1)

Block, broken, ostinato, comping and Alberti accompaniment fit meter, chord durations and range using chord tones only.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: All styles: chord tones, in range, never past the chord end.

**Acceptance Scenarios**:

1. **Given** comping, **When** generated, **Then** stabs stay inside each chord span

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Accompaniment MUST use chord tones of the current chord.
- **FR-002**: Notes MUST end by the chord boundary.
- **FR-003**: Notes MUST stay in range.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5/5 styles valid.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
