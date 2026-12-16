# Feature Specification: Export, import and export again gives the same file

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1526: AC-5: a file exported by MidiGenesis, imported and exported again, is byte-identical to the first export.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which export is meant? → A: The song's MIDI file with the default settings.
- Q: What about a track without any note or controller? → A: A MIDI file holds nothing that an import could keep of it, so it disappears at the first import; from then on the file stays the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The file stays the same (Priority: P1)

A musician exports a song, opens the MIDI file in MidiGenesis and exports it again. Both files are the same.

**Why this priority**: a file that changes by itself cannot be compared or trusted.

**Independent Test**: export, import, export, compare.

**Acceptance Scenarios**:

1. **Given** a song with key changes, tempo and meter changes, sections, controllers, bank selects and drums, **When** it is exported, imported and exported again, **Then** both files are equal byte for byte.
2. **Given** a song with an empty track, **When** it goes through import and export twice, **Then** the second and the third file are equal.

### Edge Cases

- Two notes of one key overlap: the first export shortens the earlier one; the second export finds nothing to change. When the
  first export also moved the start of a note by a tick, the second file can list note ends of one tick in another order. The music
  is the same, and from the second file on the bytes stay the same.
- A song without a title: the file carries the placeholder title, and opening it gives the song the name of the file. The title line of
  the second file is then another one; everything else is equal, and from the second file on the bytes stay the same.
- A mode that a MIDI key signature cannot name: it is kept by the text that the export adds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song file of a song that has a title, whose tracks all hold events, and of which the export moved no note start, MUST be equal byte for byte after import and a second export.
- **FR-002**: From the first import on, every further import and export MUST give the same bytes, for every song.
- **FR-003**: Bytes of today's exports MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The first and the second file are equal for the test song, which holds every kind of event that the MIDI writer knows, and for the example songs in `docs/samples` and `docs/lab/ep-pilot/midi`.

## Assumptions

- The comparison covers MIDI, not MusicXML. It also holds with `--song-marks`.
