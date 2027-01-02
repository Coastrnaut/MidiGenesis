# Feature Specification: The pivot chord's label names its key

**Feature Branch**: `feat/small-s1-music-language`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-5430. "The label of a pivot chord, for example '(pivot: vi in 0M)', shows the key as a number."

## The problem

Two tonal plans lead into another key through a chord that both keys share. One labels it `ii (pivot: vi in 0M)`, where `0M` means C major.
The other says only `(pivot)`. Nobody can read a key from either.

## Clarifications

### Session 2027-01-01 (defaults, reversible)

- Q: The return-to-tonic label says only `(pivot)`. Does it get the chord and key, too? → A: Yes; "every pivot label shows its key by name".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The label names the key (Priority: P1)

A person or a program that reads the plan of a modulation sees in words which chord of which key the shared chord was.

**Why this priority**: it is the whole feature.

**Independent Test**: make both plans in all 24 home keys and read the label of the shared chord.

**Acceptance Scenarios**:

1. **Given** C major, **When** the pivot modulation is planned, **Then** the label reads like `ii (pivot: vi in C major)`.
2. **Given** B flat major, **When** the return-to-tonic plan is made, **Then** the shared chord's label also names its chord and `Bb major`.
3. **Given** any home key and seed, **When** notes are made from the plan, **Then** they are the same as before.

### Edge Cases

- Keys with six sharps or flats are spelled by the program's one rule for key names.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every label of a shared chord MUST name the chord's place in the home key and the home key as MG-5358 spells it: note name and `major` or `minor`.
- **FR-002**: Notes, chords, key segments and random choices MUST stay as they are.
- **FR-003**: Stored songs MUST open and show what they stored.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 24 of 24 home keys both plans' labels name the right key; none contains a number with `M` or `m`.
- **SC-002**: The tests that check the notes of all six tonal plans pass unchanged.

## Assumptions

- The label is not stored in a song, a MIDI file or a hash: it lives only in the plan object, which the note maker drops (research.md). So no stored text changes, and an old label can't occur in a file.
- No risk area, so no planted fault (decision 494).
