# Feature Specification: Each note of a chord keeps its own length in the MIDI export

**Feature Branch**: `feat/w1-g021-export`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1521 AC-5: A chord whose root is held for a whole note and whose fifth for a quarter note exports with those two
lengths, and re-import reads the same lengths. Test `backlog.cap_0172.ac05_chord_notes_keep_own_durations` [fail: Export gives every
note of a chord the chord's longest or shortest length.]

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run).

- Q: Which reader counts as "independent" for the written lengths? → A: The product's raw SMF reader, used only to list events
  (note-on/note-off pairing done by the test itself), not the score import; the score import is used only for the re-import check.
- Q: Which export paths does the test cover? → A: The plain song file, the production song file and one production track file, and the
  bundle song file (`full_composition.mid`), all built from one chord.
- Q: What if the code already keeps the lengths? → A: The feature then adds the guarding test only; a change to the writer is made only
  if the test fails.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A held root under a short fifth survives the export (Priority: P1)

A musician writes a chord whose notes start together but end at different times: the root rings for a whole bar, the third for a
half note, the fifth for a quarter note. They export the song as MIDI and open it in a DAW, or import it back into MidiGenesis. Each
note still ends where it was written.

**Why this priority**: chords with notes of different lengths (a pedal root under moving upper voices) are common; an export that
evens them out changes the music without saying so.

**Independent Test**: export such a chord with every MIDI export path, read the written file with a reader that only pairs note-on and
note-off events, and import it back; compare the lengths with the written ones.

**Acceptance Scenarios**:

1. **Given** a chord at bar 1 with C4 held 1920 ticks (a whole note at 480 ticks per quarter), E4 960 ticks and G4 480 ticks, **When**
   the song file is written (plain song file, production export song file and its track file, bundle song file), **Then** the
   written file holds note-offs for C4 at tick 1920, E4 at tick 960 and G4 at tick 480, read by pairing the raw events.
2. **Given** that file, **When** it is imported back, **Then** the three notes have lengths 1920, 960 and 480.
3. **Given** the same chord with the order of the notes in the song reversed, **When** it is exported, **Then** the lengths are the same.

### Edge Cases

- Two notes of a chord with the same key and the same start are one note to MIDI; that case belongs to the existing same-key overlap
  rule (rewrite listed in the export report) and is not part of this test.
- A chord note that ends exactly where the next chord starts keeps its length (note-off before the next note-on at the same tick).
- A note-on with velocity 0 counts as a note-off when the written file is read (both are valid MIDI note ends).
- Grace notes or ties are not involved: the song stores each note with its own start and length.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every MIDI export path MUST write each note of a chord with its own length: the note-off of a note at its own end tick,
  independent of the other notes that start with it.
- **FR-002**: The MIDI import MUST read each note of such a chord back with its own length.
- **FR-003**: The test `backlog.cap_0172.ac05_chord_notes_keep_own_durations` MUST check FR-001 on the plain song file, the production
  song file, a production track file and the bundle song file, with a reader that pairs raw note-on and note-off events and does not
  use the product's import, and MUST check FR-002 through the product's import.
- **FR-004**: The test MUST fail when the export gives every note of the chord the longest or the shortest length.

### Key Entities

- **Chord**: notes of one track that start at the same tick; each keeps its own key, velocity and length.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the test chord, 3 of 3 notes have their written lengths (1920, 960, 480 ticks) in every written file checked.
- **SC-002**: After re-import, 3 of 3 notes have the same lengths.

## Assumptions

- "Export" means the song MIDI files written by `midigenesis export`, `midigenesis midi-export` and the studio exports, which all build
  their song file from the same score-to-MIDI conversion; the test checks the conversion through the plain, production and bundle paths.
- The chart (MGChart) export, whose chord lines have one length per chord by design, is not in scope.
