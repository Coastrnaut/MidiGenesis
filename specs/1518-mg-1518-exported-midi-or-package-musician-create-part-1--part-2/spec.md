# Feature Specification: the voicing of a song plan is heard

**Feature**: MG-1518 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: CAP-0172 AC-2 (same ask as part of MG-1401). Nearest: MG-152 (the word VOICING), MG-637 (what a plan word changes).

## Background

A song plan can name how the chords are spread: `HARMONY main { C | Am; VOICING DROP2 }`. Until now this word was stored and changed no note;
the check of the plan said so.

## Clarifications

### Session 2026-12-13

- Q: Which note is "the voice" when a chord doubles a tone? -> A: The highest one. Lower doubles stay where they are.
- Q: What if the voicing leaves the range or lands on a note that still sounds? -> A: The same shape is tried an octave higher, then an octave
  lower; if neither fits, the chord stays as it was.
- Q: Which parts follow it? -> A: Parts that play chords. Leads, winds, brass, bass and drums do not.

## User Scenarios & Testing

### User Story 1 - The chords sound as the plan says (Priority: P1)

A musician writes VOICING DROP2 and hears open, guitar-like chords instead of close ones.

**Why this priority**: a word that is accepted and ignored misleads.

**Independent Test**: make the same plan with CLOSE and with DROP2 and compare the chords.

**Acceptance Scenarios**:

1. **Given** a plan with a chord track and VOICING DROP2, **When** the song is made, **Then** in every chord of three or more different notes
   that fits the range the second voice from the top is an octave lower than with VOICING CLOSE, and the two songs have different hashes.
2. **Given** a plan without VOICING, **When** the song is made, **Then** it has the same notes and the same hash as before.

### User Story 2 - The plan check says when the word does nothing (Priority: P2)

**Independent Test**: check plans without a chord track and with a range that is too narrow.

**Acceptance Scenarios**:

1. **Given** a plan in which no chord track plays the harmony, **When** it is checked, **Then** there is the known warning that VOICING has no effect.
2. **Given** a chord track whose range has no room for the voicing, **When** the song is made, **Then** the chords stay as they were and the
   warning says so if this is true for all of them.

### Edge Cases

- Fewer than three different notes at a time, such as an arpeggio: unchanged.
- A doubled note: the highest of the doubles is the voice, the others stay where they are.
- A chord that does not fit the range: tried an octave higher, then an octave lower, else left as it was.

## Requirements

### Functional Requirements

- **FR-001**: With VOICING, every chord (three or more different pitch classes that start together) of an ENGINE track that is not a lead, wind,
  brass, bass or drum track MUST be played in the named voicing, counted from the close position below its highest note: CLOSE as it is;
  OPEN the second voice from the bottom an octave up; DROP2 and DROP3 the second and third voice from the top an octave down (DROP3 of three
  voices as DROP2); SPREAD the lowest voice an octave down.
- **FR-002**: The number, starts, lengths and velocities of the notes MUST NOT change by it.
- **FR-003**: Every note MUST stay in the range of its track and MUST NOT fall on a note of the track that still sounds; the shape is tried as
  it is, an octave higher and an octave lower, and a chord that fits in none of them MUST stay as it was.
- **FR-004**: A plan without VOICING MUST give the same notes and the same hash as before.
- **FR-005**: The warning that VOICING has no effect MUST appear when no chord was changed or found in the named voicing, and otherwise not.
- **FR-006**: The notes of a CADENCE goal and locked notes MUST win over the voicing.

### Key Entities

- **Voicing**: how the voices of one chord are spread over the octaves.

## Success Criteria

- **SC-001**: In the test plan 100 percent of the chords that fit have the second voice from the top an octave lower with DROP2.
- **SC-002**: All fixed hashes of plans without VOICING stay.

## Assumptions

- A saved plan with VOICING gives other notes when it is made again. That is the purpose of the request; saved songs keep their notes.
- The texts for the AI are changed together for all new words of this group.
