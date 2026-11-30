# Feature Specification: MG-011 Time model

**Feature Branch**: `main` (spec directory `011-mg-011-time-model`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-011 Time model: Define integer tick timeline, rational beats, PPQ, tempo map and meter changes. Acceptance: Round trips preserve bar boundaries and tempo-derived durations for multiple meters."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Default PPQ? → A: 480 (range 1..32767).
- Q: Where may meter changes occur? → A: Only at bar boundaries (bar-indexed).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Exact bar and time positions (Priority: P1)

Every engine places events on an integer tick timeline with exact bar boundaries across meter changes and tempo-derived durations.

**Why this priority**: All timing correctness depends on it.

**Independent Test**: Round-trip bar↔tick across 4/4, 3/4, 7/8, 6/8; tempo-derived seconds for constant and changing tempo.

**Acceptance Scenarios**:

1. **Given** meters 4/4→3/4→7/8→6/8, **When** bars are converted to ticks and back, **Then** every bar boundary round-trips exactly
2. **Given** 128 BPM for 160 bars of 4/4, **When** duration is computed, **Then** it is 300 s within 1 ms

### Edge Cases

- Rational positions not representable at the PPQ are rejected.
- Zero/negative tempo, non-power-of-two denominators and negative ticks are rejected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Time MUST be integer ticks with a configurable PPQ.
- **FR-002**: Rational quarter positions MUST convert exactly or be rejected.
- **FR-003**: A tempo map MUST store exact microseconds-per-quarter changes.
- **FR-004**: A meter map MUST anchor changes to bar indices with power-of-two denominators.
- **FR-005**: Bar↔tick and tick↔seconds conversions MUST be exact for integer bars and consistent with the tempo map.
- **FR-006**: Invalid inputs MUST raise typed errors.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Bar round trip exact for 12 bars over 4 meters.
- **SC-002**: Five-minute fixture duration error < 1 ms.
- **SC-003**: Seconds→tick→seconds round trip exact at tick 123456.

## Assumptions

- Tempo ramps are represented as discrete changes.
