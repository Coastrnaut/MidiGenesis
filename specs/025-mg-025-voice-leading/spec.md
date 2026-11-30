# Feature Specification: MG-025 Voice leading

**Feature Branch**: `main` (spec directory `025-mg-025-voice-leading`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-025 Voice leading: Choose voicings minimizing movement subject to range and spacing. Acceptance: Compare against brute-force small cases; no illegal voice crossings when forbidden."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Cost function? → A: Sum of absolute semitone movement per voice; ties resolved by first candidate (deterministic).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Smooth voicings within ranges (Priority: P1)

Chord sequences get voicings minimizing movement within voice ranges and spacing, with no crossing when forbidden.

**Why this priority**: Pads, strings and comping sound connected.

**Independent Test**: Optimal cost equals brute force; ranges/crossing verified; impossible ranges rejected.

**Acceptance Scenarios**:

1. **Given** C F G C in 3 voices, **When** voice-led, **Then** cost equals exhaustive minimum
2. **Given** ranges that cannot hold a triad, **When** requested, **Then** infeasible error

### Edge Cases

- Slash chords put the bass note in the lowest voice.
- Fewer voices than chord tones keep root and third.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Voicing search MUST minimize total movement exactly.
- **FR-002**: Voices MUST stay within their ranges and spacing limits.
- **FR-003**: Crossing MUST be prevented when forbidden.
- **FR-004**: Infeasible constraints MUST return a typed failure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: DP cost == brute-force minimum.
- **SC-002**: 0 crossings.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
