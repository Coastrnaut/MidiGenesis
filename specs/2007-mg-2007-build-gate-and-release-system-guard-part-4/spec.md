# Feature Specification: A trumpet lead is checked against the trumpet's range (MG-2007)

**Feature Branch**: `feat/small-3-0102` (ledger id MG-2007; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2007, AC-4: "A track's range check uses the instrument actually played, so a trumpet lead is gated at MIDI 54 to 82, not the synth lead range." Fail: "A trumpet lead is checked against the synth range and passes a note at 90."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A note that no trumpet plays is found (Priority: P1)

A song has a lead part. Its sound is a trumpet. The person checking the song wants to hear about notes that a trumpet can't
play, although the part is called a lead and a synthesizer lead could play them.

**Why this priority**: it is the whole request.

**Independent Test**: give the check a lead part with a trumpet sound and single notes at and beyond both ends of the range.

**Acceptance Scenarios**:

1. **Given** a lead part with a trumpet sound, **When** it plays note 90, **Then** the range check counts one fault.
2. **Given** the same part, **When** it plays 54 or 82, **Then** there is no range fault; at 53 or 83 there is one.
3. **Given** a lead part with a synthesizer sound, **When** it plays note 90, **Then** there is no range fault.

### Edge Cases

- The part is named "lead" as well: the name doesn't change the trumpet's range.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The range check MUST take the range from the part's instrument, not from its role.
- **FR-002**: A lead part with a trumpet sound MUST be checked against the notes 54 to 82, both included.
- **FR-003**: The same note in a lead part with a synthesizer sound MUST stay allowed, so that the instrument decides.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Note 90 of a trumpet lead is counted as one range fault.
- **SC-002**: The four notes around the two limits (53, 54, 82, 83) are judged fault, allowed, allowed, fault.

## Assumptions

- "Gated" means counted as a fault by the range check; whether a song with such a fault is refused is decided by its rules.
- The trumpet's range was set by an earlier feature (MG-3722) and is not changed here.
- The test name in the ledger, `analysis.range_played_instrument`, doesn't exist; the new case is part of the existing test
  for range limits by instrument.
