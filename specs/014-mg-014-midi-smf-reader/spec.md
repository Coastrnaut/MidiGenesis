# Feature Specification: MG-014 MIDI SMF reader

**Feature Branch**: `main` (spec directory `014-mg-014-midi-smf-reader`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-014 MIDI SMF reader: Parse format 0 and 1, variable-length quantities, running status, meta and SysEx safely. Acceptance: Fixtures cover malformed length, truncated events, note-off variants and bounded allocations."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: SMPTE division? → A: Rejected with midi.smpte_division (unsupported, explicit).
- Q: Format 2? → A: Rejected explicitly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Safe reading of real-world MIDI files (Priority: P1)

Format 0/1 files with running status, meta, SysEx and note-off variants parse; malformed input returns typed errors with bounded allocation.

**Why this priority**: Imported files are untrusted.

**Independent Test**: Hand-assembled byte fixtures and 12 malformed cases.

**Acceptance Scenarios**:

1. **Given** running status and velocity-0 note-offs, **When** parsed, **Then** notes pair correctly
2. **Given** a truncated event or oversized length, **When** parsed, **Then** a typed error is returned without crash

### Edge Cases

- Unknown chunks skipped.
- Event/size/track/meta limits enforced.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reader MUST parse formats 0 and 1 with PPQ division.
- **FR-002**: Variable-length quantities MUST be limited to 4 bytes.
- **FR-003**: Running status MUST be supported and cancelled by meta/SysEx.
- **FR-004**: Note-off via 0x80 and 0x90 velocity 0 MUST be recognized.
- **FR-005**: Malformed lengths, truncation, missing EOT, bad data bytes and system real-time bytes MUST yield typed errors.
- **FR-006**: Allocations MUST be bounded by configurable limits.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 12/12 malformed fixtures yield the expected error code.
- **SC-002**: 8/8 VLQ vectors.
- **SC-003**: 3000 seeded fuzz mutations: no crash.

## Assumptions

- Limits default to 64 MiB, 256 tracks, 4M events.
