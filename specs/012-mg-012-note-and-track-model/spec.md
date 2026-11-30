# Feature Specification: MG-012 Note and track model

**Feature Branch**: `main` (spec directory `012-mg-012-note-and-track-model`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-012 Note and track model: Typed note, chord, track, clip, instrument, articulation, velocity, channel and stable IDs. Acceptance: Validate illegal pitch/velocity/duration, overlap policies and percussion channel mapping."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Default same-pitch overlap policy? → A: Allow with warning; TruncatePrevious and Reject are opt-in.
- Q: Channel exhaustion behavior? → A: Explicit typed error after 15 melodic tracks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Typed, validated musical events (Priority: P1)

Notes, chords, tracks, clips and instruments carry stable IDs, channels, velocities and articulations, and illegal values are diagnosed.

**Why this priority**: Every generator writes into this model.

**Independent Test**: Validation fixtures for pitch/velocity/duration/time, overlap policies and percussion mapping.

**Acceptance Scenarios**:

1. **Given** a note with pitch 128 or velocity 0, **When** validated, **Then** a typed diagnostic names the field
2. **Given** 16 melodic tracks, **When** channels are assigned, **Then** a channels-exhausted error is returned

### Edge Cases

- Identical-onset duplicates cannot be truncated: error.
- Drum role on a non-percussion channel: error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Notes MUST have stable ID, start, duration, pitch 0..127, velocity 1..127, articulation, lock flag and motif reference.
- **FR-002**: Tracks MUST have stable ID, role, channel 0..15, program 0..127, lock/mute/solo.
- **FR-003**: Overlap policies Allow/TruncatePrevious/Reject MUST be supported.
- **FR-004**: Drum roles MUST use channel index 9; melodic tracks MUST avoid it.
- **FR-005**: Channel exhaustion MUST be an explicit error.
- **FR-006**: Duplicate or zero IDs MUST be diagnosed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 4 illegal-field fixtures diagnosed.
- **SC-002**: 3/3 overlap policy behaviors verified.
- **SC-003**: Channel assignment correct for 15 tracks; 16th melodic fails.

## Assumptions

- Clips are represented as track note ranges with motif references; separate clip objects arrive with the timeline (MG-109).
