# Feature Specification: Score notes follow the key signature

**Feature Branch**: `feat/mg-5349-sharp-key-spelling`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5349: in score.musicxml a song in F# major or D#/Eb minor gets a key signature with six sharps, but its notes have flat names.
One spelling rule for key and notes: every note that the written key signature holds is written as that signature writes it.

## Which side is wrong

The pitch class six semitones above C has two right names in music theory. F# major has six sharps (F# C# G# D# A# E#), G flat major has six
flats (Bb Eb Ab Db Gb Cb). Neither is wrong by itself, and the same holds for D# minor and E flat minor. Wrong is a score that mixes them: six sharps
at the start of the line, and behind them Gb, Ab, Bb, Db, Eb and F. A player then reads an accidental before nearly every note of the plainest
melody.

The notes are the wrong side here. The key signature of the score is the same as that of the MIDI file of the same export (MG-4194), whose bytes must
stay, and MG-1529 already tells the person that a note "written as F instead of E#" is a mistake.

## Clarifications

### Session 2026-12-29

Autonomous run: each question was answered with the recommended default (reversible, lead standing rule) and recorded here.

- Q: Sharps or flats for the two tied keys? → A: Sharps. Six flats would be as right in theory, but would change the MIDI bytes or make the score and
  the MIDI file of one export disagree (FR-005).
- Q: Does the rule hold for the two keys only, or for every key? → A: For every key; otherwise there are again two rules (FR-001, story 2).
- Q: Do the names of chords and keys elsewhere in the program change too? → A: No. They stand in song texts, prompts and registered test songs. The
  remaining difference is named in research.md as an open point for the lead.
- Q: Which name has a note held over a key change? → A: The one with which it began, as before (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song in F# major can be read (Priority: P1)

A musician exports a song in F# major and gives the score to a player. The line starts with six sharps and the notes are F#, G#, A#, B, C#, D# and E#,
so no note of the key needs an accidental.

**Why this priority**: the reported fault; today six of the seven notes of the key carry a flat or a natural against the signature.

**Independent Test**: write a score with the twelve notes of an octave in F# major and compare each written name.

**Acceptance Scenarios**:

1. **Given** a song in F# major with a note on each step of the scale, **When** its score is written, **Then** the key signature has six sharps
   and the notes are written F#, G#, A#, B, C#, D# and E#, each in the octave in which it sounds.
2. **Given** a song in the minor key on D#/Eb, **When** its score is written, **Then** the same signature and the same names are used.
3. **Given** such a score, **When** the program looks for mistakes in the notation (MG-1529), **Then** it finds no spelling mistake.

### User Story 2 - One rule for every key (Priority: P1)

For every scale and every root the score is written by one rule: a note that the signature holds is written as the signature writes it.

**Why this priority**: other keys (F lydian, C# dorian, G octatonic) mix their signature and their note names in the same way.

**Independent Test**: write a score in every key the program knows and check it with the notation check.

**Acceptance Scenarios**:

1. **Given** each known scale on each of the 12 roots, **When** a score with all twelve notes is written, **Then** the notation check finds no
   spelling mistake.
2. **Given** the choice of names before this feature (planted fault), **When** the same comparison runs, **Then** it fails for F# major and for the
   minor key on D#, and doesn't fail for any other major or natural minor key.
3. **Given** a song that changes from C major to F# major, **When** its score is written, **Then** the bars before the change keep their names
   and the bars from the change on follow six sharps.

### User Story 3 - The other scores stay as they are (Priority: P1)

A person who exported a song in C major, A minor or any other major or natural minor key gets the same score file as before.

**Why this priority**: scores are compared and shared; a fix for two keys must not move the others.

**Independent Test**: the pinned score hashes of the existing tests.

**Acceptance Scenarios**:

1. **Given** a song in a major or natural minor key other than those two, **When** its score is written, **Then** the file is the same byte for byte.
2. **Given** any song, **When** it is exported, **Then** the MIDI files are the same byte for byte.

### Edge Cases

- A note that the signature doesn't hold (D in F# major, B in F lydian) is written as before.
- A note held over a key change keeps the name with which it began, as before. When the new signature writes that sound with another name, the notation
  check still names it: E flat held into E major is "written as Eb instead of D#".
- The names of chord symbols are the song's own text (MG-2246) and stay. Only a chord symbol whose text doesn't name its root or bass is spelled by
  the same rule as the notes.
- E#, the only new name, lies in the same octave as the F it replaces. No signature the program writes holds B# or C flat, so no octave number moves.
- Drum parts have no note names and stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In score.musicxml a note whose sound is held by the key signature in force in its bar MUST be written with the letter and the accidental that
  this signature gives it.
- **FR-002**: A note whose sound the signature doesn't hold MUST be written as before this feature.
- **FR-003**: A note held over a bar line MUST keep the name with which it began in every bar.
- **FR-004**: The root and the bass of a chord symbol whose own text doesn't name them MUST follow FR-001 and FR-002; a text that names them stays (MG-2246).
- **FR-005**: The key signatures of the score and every byte of the MIDI files MUST stay as they are (MG-4194).
- **FR-006**: The sound, octave, length and place of every written note MUST stay; only its name may change.
- **FR-007**: The score of a song in a major or natural minor key other than F# major and D#/Eb minor MUST stay byte for byte.
- **FR-008**: Tests that need a score with a spelling mistake written by the program (MG-1529, its amendment 002) MUST use a note held over a key change,
  since F# major no longer has one.
- **FR-009**: Every pinned file or line whose content changes MUST be named in this feature's notes with song, file and line.

### Key Entities

- **Key signature in force**: the sharps or flats written for a bar: those of the last key change at or before it, else of the song.
- **Written name**: letter, accidental and octave of a note in the score.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In F# major and in the minor key on D#, 7 of the 7 notes of the key are written without an accidental beside the signature (before: 1 of 7).
- **SC-002**: The program's own notation check finds 0 spelling mistakes in scores of every known scale on all 12 roots.
- **SC-003**: 0 pinned score hashes and 0 MIDI bytes change.

## Assumptions

- Sharps are kept for the two tied keys because the signature, the MIDI file and the check of MG-1529 have them already.
- The name of the key and of chords elsewhere in the program (Gb major, Eb minor) isn't part of this feature: song texts, plans, prompts and
  registered test songs hold those names. See the notes in research.md.
- score.abc and score.ly write every black key with a sharp and an explicit accidental; they are read rightly but not nicely in flat keys. Not part of
  this feature.
- The signature that the score gives a church mode (its root's major key) stays, as MG-4194 decided.
