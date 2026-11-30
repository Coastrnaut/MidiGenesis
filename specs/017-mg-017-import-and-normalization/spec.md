# Feature Specification: MG-017 Import and normalization

**Feature Branch**: `main` (spec directory `017-mg-017-import-and-normalization`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-017 Import and normalization: Convert imported MIDI into clips, resolve note pairs and preserve supported metadata. Acceptance: Roundtrip tests plus explicit warnings for unsupported events and no silent data loss."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Pairing rule for overlapping same-pitch notes? → A: FIFO (first on pairs with first off).
- Q: Unsupported events? → A: Dropped with explicit warnings and counters; never silent.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Import into editable clips without silent loss (Priority: P1)

Imported MIDI becomes canonical tracks with paired notes and preserved tempo/meter/key/title; every unsupported or broken event produces a warning.

**Why this priority**: Users import existing material.

**Independent Test**: Import fixture with SysEx, lyric, unmatched off and dangling on.

**Acceptance Scenarios**:

1. **Given** SysEx and lyrics, **When** imported, **Then** warnings are recorded with counts
2. **Given** a format 0 file with two channels, **When** imported, **Then** two tracks result, drums detected on channel 10

### Edge Cases

- Meter change off a bar boundary moves to next bar with a warning.
- Zero-length notes get 1 tick and a warning.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Note pairs MUST be resolved FIFO per channel and pitch.
- **FR-002**: Tempo, meter, key and title MUST be preserved.
- **FR-003**: Format 0 multi-channel MUST split per channel.
- **FR-004**: Unsupported events MUST produce warnings and counters.
- **FR-005**: Unmatched note-offs and dangling note-ons MUST be reported and handled deterministically.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4/4 warning kinds raised in the fixture.
- **SC-002**: Multi-channel split verified.
- **SC-003**: Round trip of written files preserves notes.

## Assumptions

- Original import bytes are never modified (import is read-only).
