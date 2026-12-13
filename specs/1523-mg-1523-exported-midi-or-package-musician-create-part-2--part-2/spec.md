# Feature Specification: A single-track MIDI file for hardware

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1523: Exporting with format 0 writes a valid single-track MIDI file that the importer reads back with the same notes.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Replace the usual file or add one? → A: Add. The manifest, the other checks and the reproduction of the bundle then stay valid.
- Q: Shorten notes instead of refusing? → A: No. The text asks for the same notes; the message says which track to move to another channel.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A file for a hardware player (Priority: P1)

A musician owns a keyboard that plays only MIDI files with one track. They export with `--format-0` and copy the extra file to it.

**Why this priority**: such devices refuse or half-play the usual file with several tracks.

**Independent Test**: export, count the tracks in the file, import it and compare the notes.

**Acceptance Scenarios**:

1. **Given** a song with several tracks, **When** it is exported with `--format-0`, **Then** the bundle also holds `full_composition_format0.mid`
   with format 0 and exactly one track.
2. **Given** that file, **When** it is imported, **Then** for each channel the notes (key, start, length, velocity) are those of
   `full_composition.mid`.
3. **Given** no option, **When** the song is exported, **Then** the bundle is the same as before, byte for byte.

### Edge Cases

- Two tracks use one channel, and a note of one lies inside a longer note of the same key of the other: in one track the file could not say which ends
  when. The export is refused, names both tracks, the key and the bar, and writes nothing.
- Two tracks use one channel without such a case: allowed.
- Track names: one track can have one name. The song's title is kept; the names of the parts are not in this file.
- Bars, tempo, key and section names stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `export --format-0` MUST add `full_composition_format0.mid` to the bundle: format 0, one track.
- **FR-002**: The notes per channel MUST equal those of `full_composition.mid`.
- **FR-003**: Tempo, time signature, key and section names MUST be the same as in `full_composition.mid`.
- **FR-004**: When one track cannot carry the notes unchanged, the export MUST be refused with `midi.format0_overlap`, naming the tracks, the key and
  the bar, with nothing written.
- **FR-005**: The bundle's manifest MUST list the file with its hash.
- **FR-006**: Without the option every byte MUST stay as it is.
- **FR-007**: The song itself MUST NOT change, and nothing MUST be sent anywhere.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The file holds exactly 1 track.
- **SC-002**: 100% of the notes are read back unchanged.

## Assumptions

- The usual file stays the main file; this one is an extra copy for old players.
- Nothing was played on a hardware device.
