# Feature Specification: MG-100 Offline WAV render

**Feature Branch**: `main` (spec directory `100-mg-100-offline-wav-render`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-100 Offline WAV render: Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks. Acceptance: Independent WAV parse verifies duration and format."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Format? → A: PCM 16-bit stereo at the requested rate with a 1 s release tail; limiter prevents clipping.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Offline WAV render (Priority: P1)

Bounded PCM WAV previews with sample rate, tails and clipping checks, verified by independent parsing.

**Why this priority**: Production export/preview requirement.

**Independent Test**: WAV parsed by the C++ parser and Python wave: rate, channels, bits, duration within 1 ms; zero clipping.

**Acceptance Scenarios**:

1. **Given** a song, **When** rendered to WAV, **Then** duration = song + tail

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: WAV output MUST be verified by an independent parser.
- **FR-002**: Renders MUST be bounded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Duration exact.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
