# Feature Specification: MG-042 Bass generator

**Feature Branch**: `main` (spec directory `042-mg-042-bass-generator`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-042 Bass generator: Walking, root/fifth, pedal, syncopated and arpeggiated bass roles. Acceptance: Bass aligns with harmony and chosen groove with bounded leaps."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Leap limit? → A: Configurable (default 12 semitones); larger leaps are re-voiced to the nearest octave.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bass lines aligned with harmony (Priority: P1)

Walking, root/fifth, pedal, syncopated, arpeggiated and octave bass lines follow chords and groove with bounded leaps.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: All styles: in range, leap ≤ limit, chord root on downbeats (except pedal).

**Acceptance Scenarios**:

1. **Given** walking bass over i-VI-III-VII, **When** generated, **Then** downbeats are chord roots

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Bass MUST play the chord root on downbeats except pedal style.
- **FR-002**: Leaps MUST not exceed the configured limit.
- **FR-003**: Notes MUST stay in range.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6/6 styles valid.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
