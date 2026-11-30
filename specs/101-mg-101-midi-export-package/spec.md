# Feature Specification: MG-101 MIDI export package

**Feature Branch**: `main` (spec directory `101-mg-101-midi-export-package`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-101 MIDI export package: Export type 1 full song, per-track MIDI and alternate variations plus JSON metadata. Acceptance: Independent import verifies synchronized tempo and timeline."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Variation scope? → A: Alternative melody, bass and arrangement regenerate exactly one role with a different strategy and seed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - MIDI export package (Priority: P1)

Type 1 full song, per-track MIDI and alternate variations plus JSON metadata are exported; independent import verifies synchronized tempo and timeline.

**Why this priority**: Production export/preview requirement.

**Independent Test**: Variations change one role only; safe names; oracle confirms synchronized per-track files.

**Acceptance Scenarios**:

1. **Given** alternative_bass, **When** made, **Then** all non-bass tracks identical

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Per-track files MUST share the tempo map and timeline.
- **FR-002**: Variations MUST change only their role.
- **FR-003**: File names MUST be sanitized.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Oracle passes.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
