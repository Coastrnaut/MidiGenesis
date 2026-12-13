# Feature Specification: Chord symbols come back from a MIDI file

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1527: AC-6: chord symbols exported to MIDI come back on import as the same chords at the same ticks; a foreign file without them imports unchanged.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How are chords written? → A: As a marked text event at the chord's start, as the exact key already is.
- Q: Are they on by default? → A: No. `--song-marks` switches them on; without it the files keep their bytes.
- Q: What happens to a damaged mark? → A: It is left out with a warning; the import goes on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My chords are still there (Priority: P1)

A musician exports a song with `--song-marks`, works on the MIDI file elsewhere and opens it again. The chord symbols are the same, at the same places.

**Why this priority**: without them the AI and the score lose the harmony of the song.

**Independent Test**: export, import, compare the chords.

**Acceptance Scenarios**:

1. **Given** a song with chords that have a bass note, a Roman numeral and an unusual name, **When** it is exported with marks and imported, **Then** every chord is equal to the first one and starts at the same tick.
2. **Given** a MIDI file of another program, **When** it is imported, **Then** the song has no chords, as before.

### Edge Cases

- A mark with a wrong number, an unknown form or a length of zero is left out with a warning that names track and tick.
- The lock of a chord is not written: a lock belongs to the project.
- A chord without a length is not written. A chord that breaks another limit of the [data model](data-model.md), such as a name of
  more than 64 bytes, is written, and the import leaves it out with the same warning.
- A damaged mark is named by `midigenesis validate` with its text and counted in the warnings of `studio` commands. `analyze` shows
  no import warnings, as for every other event that an import leaves out.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis export`, `midigenesis midi-export` and `studio export` (formats mid and package) MUST offer an option that writes each chord with symbol, Roman numeral, root, bass, notes and length at its start.
- **FR-002**: The import MUST read these chords back unchanged and in time order.
- **FR-003**: A text that is no valid chord mark MUST NOT become a chord and MUST be reported in the warnings of the import when it carries the mark's name.
- **FR-004**: Without the option the files MUST keep their bytes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All chords of the test song come back equal: with a bass note, a Roman numeral, an unusual name and four notes.
- **SC-002**: A file without marks gives 0 chords.

## Assumptions

- Other programs keep text events or drop them; a dropped event cannot come back.
