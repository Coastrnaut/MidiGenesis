# Feature Specification: Sounds from track names

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3552: a song file that names no sound at all plays as all piano. The owner's MIDI files name none on purpose, because their tracks play the owner's own instruments in the DAW. The app
chooses preview sounds from the track names.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed); the first four rules are the lead's.

- Q: Which tracks? → A: Only tracks whose file or song text names no program at all. A track that names program 1 (piano) stays a piano.
- Q: Which sounds? → A: Those of the owner's own preview tool for the 26 lanes of the album; other names by the same words.
- Q: And a name the app doesn't know? → A: Sounds as today.
- Q: What does an exported MIDI file hold? → A: No program for such a track, unless the person chose another sound.
- Q: How is the choice changed? → A: With the instrument controls every track has, or by an assistant. Any sound that somebody chooses is written to the file, also the one that is heard already, and
  also the piano. (Corrected on 2026-12-13: before, the piano took the choice away.)
- Q: How does a track get back to "no program"? → A: With a choice of its own: "none" in the program box of the track list, or "none in MIDI files" in the track manager. The track keeps its sound here.
- Q: A new part (MG-3521), or a song that the app makes from such a song? → A: When the song leaves sounds to the DAW, they do so too.
- Q: Does the role of the track follow? → A: Yes. Without a program the role was a guess from "piano"; a track called "Picked bass" gets the role of a bass, so the range rules fit.
- Q: Volume, pan and echo of the preview tool? → A: Not taken over for MIDI files: they would be written into the song. A song text keeps its volumes as before.
- Q: Drum tracks? → A: Kick, snare, hats, cymbals and toms get the louder kit, "machine" the electronic one, as in the preview tool. Other names keep the standard kit.

### Session 2026-12-13

Found with `/speckit-clarify`; answered with documented, reversible defaults (no owner question needed).

- Q: What about projects that were saved before this feature? → A: They stay as they are, also in export. Sounds are chosen only when a song text or a MIDI file is read.
- Q: And sounds that an automatic search (variation of a song) puts on a track? → A: They count as chosen: the search is started by the person, and its result is accepted or not.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear the album song as a band (Priority: P1)

The musician opens a MIDI file of the album and hears bass, guitars and synths instead of 26 pianos.

**Why this priority**: the app's preview is useless for these files today.

**Independent Test**: open a file with the 26 lanes and no programs; compare the sounds with those of the song text lanes.

**Acceptance Scenarios**:

1. **Given** a MIDI file with the 26 lanes and no program, **When** it is opened, **Then** each lane has the sound of the preview tool, and one remark says "sounds chosen from the track names".
2. **Given** a file in which one track names program 1, **When** it is opened, **Then** that track is a piano, whatever its name is.
3. **Given** a file without programs whose track names say nothing ("Alpha", "Beta"), **When** it is opened, **Then** the tracks sound as before, and one remark says that MIDI files of this song name no
   sound for them.

### User Story 2 - The file for the DAW stays clean (Priority: P1)

The musician changes some notes of such a file, exports it and opens it in the DAW, where every track has its own instrument.

**Why this priority**: a program in the file would fight with the owner's instruments.

**Independent Test**: open, export, count programs.

**Acceptance Scenarios**:

1. **Given** the opened file, **When** it is exported unchanged, **Then** the new file holds no program.
2. **Given** the person sets one track to another instrument, **When** it is exported, **Then** the new file holds exactly that one program; the same when the person
   chooses the sound that is heard already, or the piano.
3. **Given** a song text in which only one lane has a `SOUND` line with a program, **When** it is exported, **Then** the file holds exactly that one program.

### Edge Cases

- A file that names a program only later in the song: it names one, so nothing is chosen.
- Program names such as "Lead guitar", "Synth bass", "Sub": the more exact words win.
- A drum track that names no program in a file where other tracks name one: the standard kit needs no program, so nothing is chosen.
- A song made from such a song ("song from source", a lane export): the marks go with the tracks.
- A song that is compiled from a plan names its sounds as always, also when the plan was read out of such a song.
- A drum track for which somebody chooses the standard kit: the file names no kit, as always; players use the standard kit then.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every track whose file names no program, the app MUST choose the preview sound from the words of its name, and the role with it. Capital letters, numbers, signs and a plural "s" make no
  difference ("12 Guitar Left", "guitars"); only whole words count ("Padding" is no pad); of several known words the more exact combination wins ("synth bass" before "bass"). Every other name is unknown.
- **FR-002**: The sounds of the 26 lanes MUST equal those of the owner's preview tool.
- **FR-003**: The choice MUST be marked in the song, survive saving, and MUST NOT appear as a program in any exported MIDI file.
- **FR-004**: Every sound that a person or an assistant chooses MUST be exported, whatever its number is: also the sound that is heard already, and also the piano. Leaving the program out again MUST be
  a choice of its own.
- **FR-005**: One remark MUST say that sounds were chosen, how many tracks have an unknown name, and for how many tracks MIDI files name no sound, so that a MIDI player uses the piano. This also holds when
  no name is known, and for lanes of a song text without a `SOUND` program.
- **FR-006**: Songs whose files name programs MUST stay byte-identical in render and export.
- **FR-007**: It applies where songs are opened (MG-3549 FR-001); readers that only compare files stay as they are. No network, no new dependency.

## Success Criteria *(mandatory)*

- **SC-001**: 26 of 26 lanes have the sound and the role of the song text lanes.
- **SC-002**: 0 programs in the exported file of an unchanged opened file without programs; 1 after one change by the person.
- **SC-003**: A file with programs in every track gives the same song as before, 0 differences.

## Assumptions

- Evidence: `core.opened_song` and `midi.song_text`; written and compiled, not run. The run is deferred to the final test run.
- The preview tool plays short guitar notes with a second, muted sound. A track of the app has one sound, so this is left out.
