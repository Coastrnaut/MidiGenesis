# Feature Specification: A low one-voice track is imported as the bass

**Feature**: MG-2234 | **Created**: 2026-12-12 | **Status**: Draft
**Source**: CAP-0593, AC-1. Nearest: MG-017 (MIDI import), MG-1392 (a file from the DAW as a new version).

## Background

An imported MIDI track gets its part in the song (its role) from the MIDI channel and the instrument number alone. Many programs,
Ableton Live among them, write no instrument number, and the number then counts as a piano. A bass line from such a file is
imported as "piano", and everything that looks for the bass (the bass checks, the accompaniment, the agents) does not find it.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which middle is used for an even number of notes? → A: The lower of the two middle pitches; a line around C3 then counts as low
- Q: How much overlap is still one voice? → A: An eighth of a quarter note; played legato overlaps that much
- Q: What if the person dislikes the choice? → A: The role can be changed as for any track; nothing else depends on the import
- Q: Does the rule look at the notes of a track with two channels as one? → A: No; each channel is its own track, as in every import

## User Scenarios & Testing

### User Story 1 - The bass line is the bass (Priority: P1)

A musician opens a MIDI file from another program. One track holds a low line, one note at a time, without a bass instrument.

**Why this priority**: the role decides how every later tool treats the track.

**Independent Test**: import a file with a low one-voice piano track and a chord track; read the roles and compare the notes.

**Acceptance Scenarios**:

1. **Given** a low one-voice track with a piano program and no bass track in the file, **When** the file is opened, **Then** that
   track is the bass, the person is told so in one line, and its notes, program, channel and controllers are as in the file.
2. **Given** a file that already has a track with a bass program, **When** it is opened, **Then** no other track becomes the bass.
3. **Given** a low track that plays chords, or a one-voice track at middle C, **When** it is opened, **Then** its role is the one from
   its program as before.

### Edge Cases

- Two low one-voice tracks: only the lower one (by its middle note) becomes the bass; the other keeps its role.
- A legato line whose notes overlap a little still counts as one voice.
- Drums, timpani, percussion and effect programs never become the bass.
- The track has no name in the file: it is then shown under the name of its role, so it is called "bass". A name from the file stays.
- The same file brought back into its song: both sides are read by the same rule, so a file without changes is still recognised as such.
- Scoring and analysis of research files read the role as before (see Assumptions).

## Requirements

### Functional Requirements

- **FR-001**: When a person opens a MIDI file as a song and no track with notes has the bass role, the lowest track that is low and
  one-voiced MUST get the bass role.
- **FR-002**: "Low" MUST mean that the middle one of its pitches in order (the lower of two middle ones) is below C3 (MIDI note 48). "One-voiced" MUST
  mean that no note starts while an earlier one still has more than an eighth of a quarter note to sound.
- **FR-003**: Tracks on the drum channel, and tracks whose program is timpani (47), percussion or sound effects (112 to 127), MUST NOT be chosen.
- **FR-004**: Only the role, and the name when the file gives none, may change; notes, program, channel and controllers MUST NOT.
- **FR-005**: The change MUST be reported as `import.bass_from_register` with the name of the track and the reason.
- **FR-006**: The rule MUST apply to the Studio's import, the command line's MIDI input, the import into a song folder and the import
  of a file as a new version.

### Key Entities

- **Role**: the part a track plays: bass, piano, drums and so on.

## Success Criteria

- **SC-001**: In 100% of the test files with one low one-voice track and no bass program that track is the bass.
- **SC-002**: In 100% of the test files the notes are the same with and without the rule.

## Assumptions

- The rule and its numbers are the lead's decision of 2026-12-12: one note at a time, middle pitch below C3, and no other bass track.
- The plain reader behind the scoring tools, the plan text from a MIDI file and the research commands keeps its roles, so that earlier
  measurements stay repeatable.
