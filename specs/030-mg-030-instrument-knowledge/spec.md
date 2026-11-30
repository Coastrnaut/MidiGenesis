# Feature Specification: MG-030 Instrument knowledge

**Feature Branch**: `main` (spec directory `030-mg-030-instrument-knowledge`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-030 Instrument knowledge: Define playable ranges, transposition, polyphony, articulation and roles. Acceptance: Fixtures enforce instrument constraints without claiming all real-world playability."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What does 'playable' mean here? → A: Range, polyphony and articulation estimates per GM instrument; not a guarantee of real-world playability.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Instrument constraints (Priority: P1)

Each role has default instruments with ranges, transposition, polyphony and articulations; tracks are checked and fitted.

**Why this priority**: Arrangements must suit instruments.

**Independent Test**: Profiles for all roles; range/polyphony violations detected; fitToRange keeps pitch class and skips locked notes.

**Acceptance Scenarios**:

1. **Given** a flute chord, **When** checked, **Then** polyphony violation
2. **Given** a locked out-of-range note, **When** fitted, **Then** unchanged

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At least 12 instrument profiles MUST define range, transposition, polyphony and articulations.
- **FR-002**: Every core role MUST map to a default instrument.
- **FR-003**: Checks MUST report range, polyphony and articulation issues.
- **FR-004**: Range fitting MUST shift by octaves and never touch locked notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20 profiles.
- **SC-002**: 10/10 roles mapped.
- **SC-003**: Fit changed exactly 1 note.

## Assumptions

- Ranges are typical professional ranges in concert pitch; MIDI is concert pitch, transposition is metadata for notation.
