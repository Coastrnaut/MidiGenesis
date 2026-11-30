# Feature Specification: MG-015 MIDI SMF writer

**Feature Branch**: `main` (spec directory `015-mg-015-midi-smf-writer`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-015 MIDI SMF writer: Write type 1 conductor track and synchronized instrument tracks, note events and meta. Acceptance: Readback with independent parser verifies ticks, channels, tempo, meter and end of track."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Same-tick ordering? → A: meta < SysEx < program < CC < bend/pressure < note-off < note-on < EOT.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Valid type 1 files for DAWs (Priority: P1)

Compositions export as type 1 with a conductor track (title, meter, tempo, key, section markers) and synchronized instrument tracks ending with EOT.

**Why this priority**: Export is the product's main output.

**Independent Test**: Byte-level independent checks plus semantic readback.

**Acceptance Scenarios**:

1. **Given** a two-track composition, **When** written, **Then** format=1, 3 tracks, tempo/meter/key meta bytes and channel-10 drums are present
2. **Given** the written bytes, **When** re-read and re-written, **Then** identical bytes result

### Edge Cases

- Muted tracks are still exported (mute is a playback state).
- Empty tracks still get EOT.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The writer MUST emit format 1 with a conductor track.
- **FR-002**: Tempo, time signature, key signature and section markers MUST be written.
- **FR-003**: Each instrument track MUST include name, program and EOT.
- **FR-004**: Ordering at equal ticks MUST be deterministic.
- **FR-005**: Readback MUST preserve ticks, channels, tempo and meter.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Independent byte checks 7/7.
- **SC-002**: Re-serialization stable.
- **SC-003**: Exactly 3 EOT events for 3 tracks.

## Assumptions

- Running status is not used when writing (valid, simpler).
