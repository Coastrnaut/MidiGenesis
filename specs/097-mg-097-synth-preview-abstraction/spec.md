# Feature Specification: MG-097 Synth preview abstraction

**Feature Branch**: `main` (spec directory `097-mg-097-synth-preview-abstraction`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-097 Synth preview abstraction: Define MIDI scheduling and sample renderer interface with original fallback oscillator. Acceptance: Offline preview plays or renders generated notes with deterministic sample timing."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Fallback instrument? → A: The original oscillator instrument set midigenesis-osc-v1 (no samples).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Synth preview abstraction (Priority: P1)

A MIDI scheduler and renderer interface with an original fallback oscillator render generated notes with deterministic sample timing.

**Why this priority**: Production export/preview requirement.

**Independent Test**: Schedule sample-exact and balanced (no stuck notes); oscillator backend renders.

**Acceptance Scenarios**:

1. **Given** a generated song, **When** scheduled at 44.1 kHz, **Then** every note-on has a note-off at the exact sample

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The schedule MUST be sample-accurate with offs before ons at equal samples.
- **FR-002**: A fallback backend MUST always be available.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Balanced schedule verified.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
