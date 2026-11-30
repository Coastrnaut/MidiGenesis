# Feature Specification: MG-018 MIDI validation

**Feature Branch**: `main` (spec directory `018-mg-018-midi-validation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-018 MIDI validation: Detect hanging notes, invalid channel, negative times, extreme event counts and collisions. Acceptance: Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Fuzz seed and iterations? → A: Seed 20261129, 3000 mutated files per test run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Malformed data is diagnosed, never crashes (Priority: P1)

Hanging notes, invalid channels, negative times, extreme event counts and collisions produce diagnostics; a seeded fuzzer exercises parser and validator.

**Why this priority**: Untrusted input safety.

**Independent Test**: Seeded fuzz plus validator fixtures.

**Acceptance Scenarios**:

1. **Given** 3000 seeded corruptions, **When** parsed and validated, **Then** every case returns a result or typed error
2. **Given** channel 16 and a 2^40-tick note, **When** validated, **Then** invalid_channel and extreme_duration are reported

### Edge Cases

- Event-count limit triggers score.too_many_events.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Validation MUST report hanging/extreme notes, invalid channels, negative times, extreme event counts and same-pitch collisions.
- **FR-002**: A seeded fuzzer MUST mutate valid files (byte flips, truncation, insertion).
- **FR-003**: Diagnostics MUST be human-readable with codes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3000/3000 fuzz cases handled.
- **SC-002**: All listed diagnostic codes covered by tests.

## Assumptions

- Coverage-guided fuzzing (libFuzzer) is a future enhancement (MG-125).
