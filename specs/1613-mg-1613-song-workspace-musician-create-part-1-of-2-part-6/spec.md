# Feature Specification: Lyric prosody from the brief

**Feature Branch**: `feat/w1-g006-workspace`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1613 (ledger AC-6): "Keep only lyric prosody here: one note per syllable and stressed syllables on strong beats,
with the syllable split and stress marks taken from the brief (no claim of automatic stress detection). Genre grooves are
covered by MG-039; MIDI 2.0 belongs to MG-1064. Neither gets an AC here." Test name chosen here (the ledger names none):
`backlog.cap_0223.ac06_lyric_prosody_from_brief`.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (no owner question needed).

- Q: Which stress mark notation is used? → A: A leading apostrophe on a syllable; an apostrophe inside a syllable is text.
- Q: Which track gets the lyric? → A: The first track with the lead role; without one the lyric is not set and the report says so.
- Q: What grid are syllables placed on? → A: Eighth-note slots (the beat split in two in simple metres, the eighth in compound metres).
- Q: How long is each note? → A: Until the next syllable's onset, at most one bar; the last syllable of a line lasts to its next strong slot.
- Q: Where does the lyric start? → A: At the first verse section, else at bar 1.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Set my words to the melody (Priority: P1)

A songwriter writes the lyric into the brief with the syllables split by hyphens and each stressed syllable marked with a
leading apostrophe: `'ev-ery 'night I 'dream of 'you / and 'all the 'things we 'do`. When the song is composed, the lead line
of the first verse has exactly one note per syllable, and every marked syllable starts on a strong beat of its bar.

**Why this priority**: a melody that puts weak syllables on the downbeat or has more or fewer notes than syllables cannot be
sung as written.

**Independent Test**: compose a song from a brief with a planted lyric and read the lead notes in the lyric's bars.

**Acceptance Scenarios**:

1. **Given** a brief with a lyric, **When** the song is composed, **Then** the lead track's notes from the lyric's first bar
   to its last note number exactly the syllables, in order, and each syllable maps to one note.
2. **Given** a stressed syllable, **When** it is placed, **Then** its note starts on a strong beat (4/4: beats 1 and 3; 2/4
   and 3/4: beat 1; 6/8: beats 1 and 4 of the eighths; 12/8: the first eighth of the first and third groups; other metres:
   beat 1), and no unstressed syllable starts on a strong beat.
3. **Given** a lyric with two lines (separated by `/` or a new line), **When** it is placed, **Then** each line starts in a
   new bar, at its first slot allowed for the line's first syllable (beat 1 when stressed).
4. **Given** the same brief and seed, **When** the song is composed twice, **Then** the lead notes are identical.

### User Story 2 - The brief is the only source of stress (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a lyric with no stress marks, **When** placed, **Then** every syllable is treated as unstressed (no stress is
   guessed) and the composer report says no stress marks were given.
2. **Given** a brief without a lyric, **When** the song is composed, **Then** the song is exactly as before this feature.

### Edge Cases

- A lyric over 4,096 bytes or 512 syllables, an empty syllable (`a--b`), a mark with no syllable (`'`), or control
  characters: the brief is refused with `composer.brief.lyrics`.
- An apostrophe inside a syllable (`don't`) is part of the text, not a stress mark.
- The song has no lead track: the song is composed as before and the report says the lyric was not set.
- The lyric needs more bars than the song has after its start: the brief's lyric is placed as far as the song goes and the
  report names the number of syllables left out (never a silent cut).
- Pitches: each note keeps the pitch of the composed lead note sounding at its onset; where none sounds, the nearest chord
  tone to the previous note is used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The brief MUST accept an optional lyric text in which `-` splits syllables, spaces split words, `/` or a new
  line splits lines, and a leading `'` marks a syllable as stressed.
- **FR-002**: Placing a lyric MUST give exactly one note per syllable, in order, without overlaps.
- **FR-003**: Every stressed syllable MUST start on a strong beat as defined in User Story 1; no unstressed syllable MAY
  start on a strong beat.
- **FR-004**: Stress MUST come only from the marks in the brief; no automatic stress detection is claimed or performed.
- **FR-005**: Each lyric line MUST start in a new bar, at the first slot allowed for its first syllable; the lyric starts at the first verse section (else
  bar 1).
- **FR-006**: The lead track's notes in the lyric's span MUST be replaced by the lyric notes; notes outside it and other
  tracks are unchanged; results are deterministic for a given brief and seed.
- **FR-007**: Invalid lyric text MUST be refused with `composer.brief.lyrics`; a brief without a lyric MUST compose exactly
  as before; the lyric MUST round-trip through the brief record and the song package.
- **FR-008**: The composer report MUST state how many syllables were set, how many were left out and whether stress marks
  were given.

### Key Entities

- **Lyric**: lines of syllables; each syllable has its text and a stressed flag.
- **Lyric placement**: one note per syllable with its onset, length and pitch.

## Success Criteria *(mandatory)*

- **SC-001**: For every planted lyric in the test (several metres), note count equals syllable count.
- **SC-002**: 100% of stressed syllables start on strong beats and 0% of unstressed syllables do.
- **SC-003**: A song composed without a lyric is byte-identical to the song composed before this feature.

## Assumptions

- Genre grooves (MG-039) and MIDI 2.0 (MG-1064) are out of scope.
- Lyric text is not written into the MIDI file here (no lyric meta events); only the note placement is in scope.
- One lyric per song, placed once from its start.
