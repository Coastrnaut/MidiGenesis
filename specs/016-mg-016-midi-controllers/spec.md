# Feature Specification: MG-016 MIDI controllers

**Feature Branch**: `main` (spec directory `016-mg-016-midi-controllers`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-016 MIDI controllers: Support program change, CC, sustain, pitch bend, aftertouch and deterministic same-tick ordering. Acceptance: Roundtrip representative controllers and reject out-of-range data."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Pitch bend representation? → A: Signed -8192..8191 in the score; 14-bit LSB/MSB in the file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Expressive controllers survive round trips (Priority: P1)

Program change, CC (incl. sustain), pitch bend, channel and poly aftertouch round trip with deterministic same-tick ordering; out-of-range values are rejected.

**Why this priority**: Expression is part of production MIDI.

**Independent Test**: Controller round-trip fixture and invalid-value validation.

**Acceptance Scenarios**:

1. **Given** bend extremes -8192 and 8191, **When** round-tripped, **Then** values are preserved
2. **Given** CC value 200, **When** validated, **Then** score.invalid_control is reported

### Edge Cases

- Program change at tick 0 becomes the track program.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: All five controller kinds MUST be represented.
- **FR-002**: Round trip MUST preserve values including bend extremes.
- **FR-003**: Same-tick ordering MUST follow the documented rank.
- **FR-004**: Out-of-range controller data MUST be rejected by validation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 controller kinds round-trip.
- **SC-002**: Ordering rank monotone at every tick.
- **SC-003**: 2/2 invalid values diagnosed.

## Assumptions


