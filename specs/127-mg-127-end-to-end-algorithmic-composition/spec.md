# Feature Specification: MG-127 End-to-end algorithmic composition

**Feature Branch**: `main` (spec directory `127-mg-127-end-to-end-algorithmic-composition`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-127 End-to-end algorithmic composition: Generate original five-minute multitrack progressive electronic song offline and export complete package. Acceptance: 128 BPM D minor 160 bars in 4/4 with seven requested roles; MIDI and audio validation, listening review pending if unavailable."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Listening review? → A: Not performed by a human; recorded as pending. Automated acceptance is checked by an independent oracle.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - End-to-end algorithmic composition (Priority: P1)

The CLI composes the 160-bar 128 BPM D minor reference song offline and exports the full bundle.

**Why this priority**: Release-readiness requirement.

**Independent Test**: e2e.reference_song: raw-MIDI tempo 468750 µs/quarter and 4/4, sections 16/32/32/16/48/16, seven roles, energy arc, motif/theme recurrence, WAV 301 s; negative techno bundle rejected.

**Acceptance Scenarios**:

1. **Given** the CLI bundle, **When** checked, **Then** all specification items pass

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song MUST match the fixture specification.
- **FR-002**: MIDI and audio MUST be validated independently.
- **FR-003**: Listening review MUST be reported as pending if not done.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Oracle passes; negative case fails.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
