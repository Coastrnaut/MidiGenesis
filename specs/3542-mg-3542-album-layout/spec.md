# Feature Specification: Album layout

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3542: an album holds one layout for all its songs, and exports all songs in one go.

The owner, 2026-12-12: "i want to be able to build large comprehesive multlayered songs for an album in ableton ... export like 20 layers for each midi file ... 20 or 30 reusable instrutment configs in ableton ... i also need the midis to have more channels".

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Does the stored layout follow the file it came from? → A: No. The album keeps its own copy, so a later change of the file cannot change the album.
- Q: Are empty lanes kept? → A: Yes, always, because the point is the same set of tracks for every song.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export the album (Priority: P1)

The musician names the songs in album order and gets one file per song, all with the same lanes.

**Why this priority**: one DAW set then serves the whole album.

**Independent Test**: export three songs with one layout and compare the track names.

**Acceptance Scenarios**:

1. **Given** three song files and a layout, **When** the album is exported, **Then** three files "01 ...", "02 ...", "03 ..." have the same lanes in the same order.
2. **Given** one song of three that cannot be read, **When** the album is exported, **Then** it is refused and no file is written.

### User Story 2 - The album remembers its layout (Priority: P2)

The layout belongs to the album project, so that nobody exports one song with another one.

**Why this priority**: a changed layout in the middle of an album costs hours in the DAW.

**Independent Test**: store a layout in an album, export, and change the original file.

**Acceptance Scenarios**:

1. **Given** an album with a stored layout, **When** the original layout file changes later, **Then** the album still exports with the stored one.
2. **Given** an album without a layout, **When** it is opened and saved, **Then** its bytes are as before.

### Edge Cases

- Two songs with the same title: the number in front keeps the names apart.
- An existing target folder with files of the same names: refused.
- A part without a lane in one song: its track comes after the lanes in that file only; the album report lists it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST export several songs in the given order with one layout; every file MUST have every lane of the layout, also empty ones.
- **FR-002**: File names MUST start with the song's number in the album, with two digits, or three when there are more than 99 songs. An album has at most 999 songs; the count MUST be checked before a song is read.
- **FR-003**: An album project MUST be able to store one layout and MUST export all its songs with it.
- **FR-004**: An album without a stored layout MUST keep its bytes.
- **FR-005**: A refused or failed album export MUST leave no file.
- **FR-006**: One report MUST list every song with its placed and unplaced parts.
- **FR-007**: A part name that is not on the same lane in every song that has it MUST get one report line with the lanes and the songs, and one assignment MUST put it on one lane in every song.
- **FR-008**: A lane MUST have the same MIDI channel in every song, whatever is on it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For an album of 3 songs, the list of lane tracks and their channels is the same in all 3 files.

## Assumptions

- The songs are finished; the export does not change their order or content.
