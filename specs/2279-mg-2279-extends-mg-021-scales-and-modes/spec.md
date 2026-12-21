# Feature Specification: The transform report names transposed notes that leave the key

**Feature Branch**: `feat/g-engines-3`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2279 (extends MG-021): "AC-1: warn transposed note outside target mode @ transform-report." Test
`backlog.r8_006.ac01`.

## Clarifications

### Session 2026-12-20

Autonomous run: the answers are reversible defaults, not owner approvals.

- Q: Which report is "the transform report"? → A: Two places that transpose written notes and say what they did: the
  relation report of a motif answer, and the result of `studio edit apply`. The third place, `TRANSFORM TRANSPOSE` in a
  plan, already warns (`mgl.motif.out_of_key`, MG-1409) and stays as it is.
- Q: What is the target mode? → A: The key and scale in force where the moved note sounds, key changes included.
- Q: Is a note that was already outside the key named? → A: No. Only a note that was in the key before the move and is
  outside it after the move.
- Q: Is the edit refused? → A: No. The notes are written as asked; the report only names them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The motif answer names notes outside the key (Priority: P1)

A musician answers a motif at another pitch. The report says which notes fall outside the key at the new place, so the
musician can choose a scale-step answer or keep the colour on purpose.

**Why this priority**: It is the acceptance text.

**Independent Test**: Answer a C major motif five and six semitones up and read the report.

**Acceptance Scenarios**:

1. **Given** the notes C, E and B in C major, **When** the motif is answered 5 semitones up, **Then** the notes are F, A
   and E and the report has no warning.
2. **Given** the notes C, F and B in C major, **When** the motif is answered 5 semitones up, **Then** the report warns
   about one note, B flat, with its place and the key C major.
3. **Given** a song that changes to G major before the answer, **When** a motif with F is repeated there at the same
   pitch, **Then** the report warns that F is outside G major.

---

### User Story 2 - A transposing edit names notes outside the key (Priority: P1)

A person or a program moves notes with `studio edit apply`. The result lists the notes that left the key.

**Why this priority**: This is the report that users see on the command line.

**Independent Test**: Apply a transpose operation to a stored song in C major and read the warnings of the result.

**Acceptance Scenarios**:

1. **Given** a stored song in C major, **When** a transpose operation moves an E up one step of the scale (1 semitone),
   **Then** the result has no warning.
2. **Given** the same song, **When** a transpose operation moves a C up 1 semitone, **Then** the notes are changed as
   asked and the result has one warning that names C sharp and C major.
3. **Given** a song without a declared key, **When** notes are transposed, **Then** there is no warning.

### Edge Cases

- A drum note has no key: it is never named.
- More than eight different pitches: eight are named and the rest are counted.
- Two moves in one operation file: each is reported on its own.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The motif answer report MUST contain one warning that names each different pitch that was in the key at
  its source place and is outside the key at its new place, with the place of the first such note and the name of the key.
- **FR-002**: The result of `studio edit apply` MUST contain such a warning for every `transpose` or `move` operation
  that takes notes out of the key.
- **FR-003**: The notes written, the acceptance or refusal of the edit and the exit code MUST NOT change.
- **FR-004**: A report without such a note MUST stay byte-identical to the report before this feature.
- **FR-005**: Drum tracks, percussion tracks and songs without a declared key MUST NOT cause a warning.
- **FR-006**: The warning MUST say how to stay in the key (move by scale steps).

### Key Entities

- **Warning**: the pitches that left the key, the bar of the first one, the key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted cases every note that leaves the key is named and no other note is (0 missed, 0 false).
- **SC-002**: The existing report tables of the motif answer are unchanged.

## Assumptions

- Extends MG-021, which is passed; its folder and its scale rules are not changed.
- MCP `arrangement.apply` moves a whole part and is outside this feature.
