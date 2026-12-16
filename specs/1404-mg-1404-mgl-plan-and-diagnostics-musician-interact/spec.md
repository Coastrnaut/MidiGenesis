# Feature Specification: bar levels, promises of a track and the scale

**Feature**: MG-1404 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: CAP-0108 AC-1, AC-2, AC-3

## Background

A song plan shapes whole sections. A musician also wants to thin out or lift a single bar, to state limits that a part must keep (which drum
notes the kit has, how far a melody may jump), and to name a scale such as blues beside the key, with the words kept as written.

## Clarifications

### Session 2026-12-13

The lead decided in advance that the documented default is taken where it can be changed later.

- Q: Does a broken promise stop the song? → A: no, it is a warning with the bar; the notes stay.
- Q: How is intensity measured? → A: 0 to 1 as ENERGY is, 0.5 changes nothing; only velocities change.
- Q: What does the scale change? → A: the notes the engines use; chord numerals and key changes still use the key.
- Q: How are the bars counted? → A: from 1 inside the section, as in the rest of the section's statements.
- Q: A section has ENERGY or a velocity curve (MG-1519), and one of its bars has an intensity: which counts? → A: both, the bar last; the more exact
  statement may move its bar away from the curve.

## User Scenarios & Testing

### User Story 1 - The plan checks what a track promises (Priority: P1)

**Why this priority**: a drum note that the kit does not have stays silent, and nobody notices.

**Independent Test**: a drum track with a declared kit and one exact note outside it; a melody with a leap limit and one large leap.

**Acceptance Scenarios**:

1. **Given** a drum track that declares the notes 36, 38 and 42 and a written hit on 49 in bar 2, **When** the plan is checked, **Then** a warning names
   the track, note 49 and bar 2.
2. **Given** a melody with a leap limit of 7 semitones and a leap of 12 into bar 3, **When** the plan is checked, **Then** a warning names the track, the two
   notes and bar 3.
3. **Given** a part that keeps its promises, **When** the plan is checked, **Then** there is no such warning.

### User Story 2 - Single bars get their own level (Priority: P2)

**Independent Test**: the same plan with and without levels for one bar.

**Acceptance Scenarios**:

1. **Given** a section of four bars with a lower intensity in bar 3, **When** the song is made, **Then** the notes of bar 3 are softer and all other
   bars are the same as without it.
2. **Given** a polyphony of 1 in bar 2, **When** the song is made, **Then** no track except drums has two notes of bar 2 sounding together, and the
   other bars are the same.

### User Story 3 - The scale has its own word (Priority: P3)

**Independent Test**: a plan with the key A minor and the scale blues; write it again and make the song.

**Acceptance Scenarios**:

1. **Given** a plan with the key A minor and the scale blues, **When** it is formatted, **Then** both words are still there.
2. **Given** this plan, **When** the song is made, **Then** the engines use the notes of A blues, and chord numerals are still read in A minor.

### Edge Cases

- More than 20 broken promises of one kind in a track: the first 20 are named, then their total.
- The same drum note several times in one bar: one warning with the number of times.
- The finished song and its key signature keep the key of the plan; the scale only forms the notes.
- Chords in a part with a leap limit: the highest notes are compared. A leap over a rest counts too.
- A bar outside the section, an empty list of drum notes, a limit below 1 or an unknown scale: the plan is refused with the reason.
- A drum map on a track that is not a drum or percussion track: refused.
- A bar named twice in a section: refused.
- A note held over from the bar before: it is not counted in the polyphony and not cut, because notes of other bars do not change.
- Exact notes of the person and locked notes: levels do not change them and do not count them; promises are checked on them too.
- A key change later in the plan: the scale stays the one that is named, as the notes of engines do not follow key changes today either.

## Requirements

### Functional Requirements

- **FR-001**: A section MUST be able to name an intensity (0 to 1, 0.5 changes nothing) and a polyphony (1 to 16) for one bar or a range of its bars.
- **FR-002**: Intensity MUST change only the velocities, and polyphony only the number and ends, of notes that start in these bars. Notes of other bars
  MUST NOT change.
- **FR-003**: With polyphony n, at most n notes that start in the bar MUST sound together in a track, drums excepted. The highest and the lowest
  note stay longest; a held note ends where a new one needs its place.
- **FR-004**: A track MUST be able to declare the drum notes of its kit and the largest leap in semitones. The compiled song, including exact notes,
  MUST be checked against them, and each break MUST be reported as a warning with its bar. The notes are not changed.
- **FR-005**: A plan MUST be able to name a scale beside its key. The engines, the steps of
  MG-1409 and DEVELOPMENT use the scale; chord numerals and key changes use the key.
- **FR-006**: Reading and writing a plan MUST keep all these words and values.
- **FR-007**: Plans without these words MUST give the same notes and hash as before.

## Success Criteria

- **SC-001**: In the test plans every planted bad note is reported with its bar, and no good note is.
- **SC-002**: In the test plans 100 percent of the notes outside the named bars are unchanged.
- **SC-003**: All fixed hashes of older plans stay.

## Assumptions

- The promises warn and do not repair: the person decides whether the note or the promise is wrong.
