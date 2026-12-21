# Feature Specification: A plan can name a tuning table and the exported MIDI plays it

**Feature Branch**: `feat/g-audio-export`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1424 (CAP-0360), AC-1: "An MGL plan may name a tuning table (cents per scale degree); the exported MIDI
realises it with per-note pitch bend on separate channels, so a 19-TET fixture plays its pitches within 1 cent with no
hand-drawn bends. Test mgl.tuning_table.realised [fail: The tuning is accepted but ignored, so the export is plain
12-TET.]"

## Clarifications

### Session 2026-12-20

- Q: How does a plan write the table? → A: One line for the whole song, `TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684`: a name and the cents of every degree above the tonic, whole or decimal. The cents are always written; there is no built-in list of names.
- Q: What does a note between two degrees play? → A: The place in proportion between its two neighbours, with one warning that counts these notes; a table with 12 entries has no such notes.
- Q: What happens to a chord that needs more bends than channels are free? → A: Compiling refuses the plan with the numbers. After a later edit the export plays such a note on the part's first channel without its own bend and says in the report how many notes of which part this touched.
- Q: A part already sets a bend range or draws bends. What wins? → A: Both hold: the part's own range is kept and the tuning is worked out in it; its bends are added to the tuning.
- Q: Is the tuning heard in the studio's own sound? → A: No. The language reference says so, and compiling a tuned plan gives a remark that only synthesizers that follow pitch bend play it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write a song in another tuning (Priority: P1)

A musician writes a plan in D major and adds one line that names a tuning and lists, for each degree of the scale, its
distance from the tonic in cents. They export MIDI. Any synthesizer that follows pitch bend plays the song in that
tuning; the musician draws no bend by hand.

**Why this priority**: it is the whole value of the feature.

**Independent Test**: compile a plan with the seven major degrees of 19 equal steps to the octave, export it, and work
out the sounding pitch of every note from the file alone: key, bend range and bend of its channel at its start.

**Acceptance Scenarios**:

1. **Given** a plan with a 19-step tuning, a melody and chords, **When** its MIDI is exported, **Then** every pitched
   note sounds within 1 cent of the pitch the table gives.
2. **Given** a chord whose notes need different bends, **When** it is exported, **Then** those notes are on separate
   channels, so that no note bends another.
3. **Given** a plan without a tuning line, **When** it is exported, **Then** the file is byte for byte what it was
   before this feature.
4. **Given** the same tuned plan, **When** it is exported twice, **Then** both files are identical.

---

### User Story 2 - A wrong table is refused where it is written (Priority: P1)

A musician who mistypes a table learns which entry is wrong, instead of getting a file in the ordinary tuning.

**Why this priority**: silence would look like success.

**Independent Test**: validate plans with one mistake each and read the diagnostic's code and position.

**Acceptance Scenarios**:

1. **Given** a table that does not start at 0, is not rising, reaches 1200, has the wrong number of entries or moves a
   degree more than 200 cents, **When** the plan is validated, **Then** it is refused with a diagnostic at the table or
   the wrong entry.
2. **Given** a name without cents, or something that is not a number in the list, **When** the plan is read, **Then** it
   is refused at that place.
3. **Given** a tuned song that needs more channels than a MIDI file has, **When** it is compiled, **Then** it is refused
   with the number needed and the number available.

### Edge Cases

- `CHANNELS REPEAT` does not lift the limit: a tuned song whose parts need more than 15 melodic channels is refused with it
  too, because a repeated channel would bend another part's notes.
- Every MIDI file the product writes from the song follows the tuning (song, stems, production, planned files, bundle).
  The written score (MusicXML, ABC), the built-in sound and the studio's piano roll show and play the ordinary notes.
- Drum parts are not tuned and keep the drum channel.
- A note between two degrees of the scale takes the pitch in proportion between its neighbours, and the plan gets one
  warning that names how many notes this touched.
- A bend written by hand in a tuned part is added to the tuning; the sum is limited to the bend range. A
  part that sets its own bend range keeps it.
- After a key change the table stays on the plan's own tonic, as a fixed-pitch instrument does.
- A song edited after compiling so that its notes no longer fit into the channels: the export says so in its report,
  names the part and counts its notes that could not be tuned.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A plan MAY contain one line `TUNING <NAME> <cents> <cents> ...`, and the JSON form of the plan the same as
  `tuning` with `name` and `cents`. Reading and writing the plan in either form MUST keep name and numbers.
- **FR-002**: The table MUST have one entry per degree of the scale in use (SCALE if given, else the scale of KEY), or
  12 entries, one per semitone above the tonic. It repeats at the octave.
- **FR-003**: A table MUST start at 0, rise strictly, stay below 1200 and place each degree at most 200 cents from
  its ordinary place. Anything else MUST be refused with a diagnostic at its place; no table may be ignored.
- **FR-004**: The exported MIDI MUST make each pitched note sound within 1 cent of its table pitch, using a bend set
  before the note and a stated bend range (2 semitones, or the range the part sets itself), and MUST never bend a sounding note of another pitch class.
- **FR-005**: Parts of a tuned song MUST keep their instrument, volume, pedal and other controllers on every channel they
  use. The drum channel MUST stay for drums, and two parts MUST NOT share a channel because of the tuning.
- **FR-006**: A plan that needs more melodic channels than the 15 of a MIDI file MUST be refused with a diagnostic. An
  export of a song that was edited past that limit MUST report it.
- **FR-007**: The compiled song MUST record the tuning's name and values, so every MIDI export of that song, now or
  after saving and opening the project, uses it. Compiling MUST remark that the built-in sound plays the ordinary tuning.
- **FR-008**: A plan without `TUNING` MUST parse, compile and export the same bytes as before; every plan in the
  existing version corpora proves it.
- **FR-009**: The language records (grammar, schema, references, version corpus) MUST carry the new line under new
  revision numbers, and the older entries MUST stay as they are.

### Key Entities

- **Tuning table**: a name of 1 to 32 letters, digits or underscores, and a rising list of cents above the tonic.
- **Tuning of a song**: the name and the shift, in cents, of each of the 12 pitch classes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the 19-step example 100% of the pitched notes sound within 1 cent of 63.158 cents times their step
  number, measured from the exported file alone (`mgl.tuning_table.realised`).
- **SC-002**: With the table accepted but ignored, that test fails.
- **SC-003**: 100% of the plans in the existing version corpora export the same bytes with and without this feature.
- **SC-004**: Each kind of wrong table of User Story 2 is refused with its place.

## Assumptions

- Lead decision of 2026-12-20: the language needs one new line for AC-1, so the grammar revision goes from 6 to 7 and the
  schema revision from 8 to 9, following MG-1959. The change is additive only: old plans and old corpus entries stay as
  they are, and the records are made by the repository's own generators.
- `TUNING` is not a reserved word, so plans that use it as a name still read.
- A tuning whose octave is not 1200 cents and tables with other periods are out of scope.
- The built-in sound renderer plays the ordinary tuning and says nothing about pitch bends of the export; hearing the
  tuning needs a synthesizer that follows pitch bend. This limit is written in the language reference.
- Importing the exported file splits a tuned part by channel, as for any file that spreads a part over channels.
- This is not the low guitar tuning of MG-3538, which moves written notes by whole semitones.
