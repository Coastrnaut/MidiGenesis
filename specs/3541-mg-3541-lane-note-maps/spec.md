# Feature Specification: Lane note maps

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3541: per lane, a drum-key map, an allowed range and key switches are applied on export only.

The owner, 2026-12-12: "i want to be able to build large comprehesive multlayered songs for an album in ableton ... export like 20 layers for each midi file ... 20 or 30 reusable instrutment configs in ableton ... i also need the midis to have more channels".

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: In which order are map and range applied? → A: The map first; the range speaks about the keys that the instrument receives.
- Q: How long before a note is a key switch played? → A: A 32nd note before it, but never before the start of the note that precedes it, and at the song's start at the earliest; it ends where the note starts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Notes that fit the instrument (Priority: P1)

A drum library expects the kick on another key, and a guitar tuned to drop C may go down to C1. The lane says so once.

**Why this priority**: a wrong key plays the wrong drum or nothing.

**Independent Test**: export with and without the map and compare the notes.

**Acceptance Scenarios**:

1. **Given** a lane that maps key 36 to key 24, **When** a song is exported, **Then** the kick notes are on key 24 and the song itself still has key 36.
2. **Given** a guitar lane with the range C1 to E5, **When** a part goes down to C1, **Then** nothing is reported; with the lowest note D1 the C1 notes are counted in the report and still written.

### User Story 2 - Key switches (Priority: P2)

A lane names the key that switches its instrument to muted notes or to staccato.

**Why this priority**: one lane then serves both playing styles.

**Independent Test**: export a lane with two parts, one of them muted, and read the keys before their notes.

**Acceptance Scenarios**:

1. **Given** a lane whose key switch C0 stands for parts with the word "mute", **When** both guitar parts are on the lane, **Then** C0 is played shortly before each group of muted notes and the switch of the other part before its notes.

### Edge Cases

- A map sends two keys to one key: both are written; notes that then double are written once and counted.
- A key switch lies inside the range of the notes: the layout check warns. A note of the music that lies on a switch key, also after the map: counted in the report.
- A note follows another one within a 32nd: its key switch comes after the start of the earlier note, so that one keeps its style.
- No time before the note (the song's start, or one tick after another note) and a switch key above it: the report counts the switches that come too late.
- Notes that start together and need different switches: the first one that has a switch decides; the report counts the others.
- Notes outside the range are never moved or removed.
- A lane without map, range and switches: the export is as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A lane's note map MUST change the key of each note of that lane in the exported file only. An entry MAY count only for parts with a word in their name.
- **FR-002**: Notes outside a lane's range MUST be counted and named in the report, and MUST be written unchanged. The range of a lane MUST be used instead of a standard range.
- **FR-003**: A key switch MUST be written before the first note it applies to and again when the playing style changes; it MUST be chosen by the note's articulation or by a word in the part's name.
  Every note that may sound in another style than meant MUST be counted in the report.
- **FR-004**: The report MUST count mapped notes, notes out of range and key switches per lane.
- **FR-005**: No map for a named product MUST be shipped; the shipped layouts MUST use General MIDI drum keys only.
- **FR-006**: The song MUST NOT change; a layout without these fields MUST give the same file as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 notes of the song differ before and after the export.
- **SC-002**: For a lane with a full drum map, 100% of its notes are on the mapped keys.

## Assumptions

- The musician takes the keys from the manual of the instrument.
