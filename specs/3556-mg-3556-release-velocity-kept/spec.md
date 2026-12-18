# Feature Specification: Note release velocity is kept

**Feature Branch**: `feat/mg-3556-3560`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3556: a new note field keeps the release velocity of imported notes through edit and export; today the loss is only named. Acceptance: a note with a release velocity keeps it through import, edit and export, with one round-trip case."

## Background

A MIDI note ends with a note-off that carries a release velocity: how fast the key was let go. Some instruments use it (for example a release sample that is louder after a fast release). Today, when a person opens a MIDI file in the studio or imports it into a project, every release velocity other than the two usual values (0 and 64) is lost, and the import report says so ("release velocity of N notes not kept", MG-1604). Every song MidiGenesis writes ends its notes with release velocity 64.

## Clarifications

### Session 2026-12-18

- Q: Which ways of reading a MIDI file keep the release velocity? → A: Only opening a file in the studio and importing a file into a project (`midigenesis_ws import`, the legacy import). Chart commands, decompiling, analysis, reference, identity and re-import checks keep reading without it (lead guard rail: no chart export or delivered song may change).
- Q: Is the release velocity shown or edited in the studio? → A: No; it is kept and written back only. Showing it is later work.
- Q: How is it stored in a saved song? → A: As an extra value on the note only when the note has one, so songs without any keep their stored form and content hashes byte for byte.
- Q: What does an edit that makes a new note (a generator, MGL, a paste of new notes) give? → A: No release velocity (written as 64), as today.
- Q: Does a release velocity of 64 count as one? → A: No; 64 (and 0) are the usual end and are not kept, so a note ending with 64 stays without one and is written with 64.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An imported note keeps its release velocity (Priority: P1)

A person opens a MIDI file in the studio (or imports it into a project) whose notes end with release velocities such as 20 or 110. The notes keep these values, editing a note's pitch, start or length keeps its value, and exporting the song writes it back on that note's note-off.

**Why this priority**: it is the whole feature: the loss stops for the person's own files.

**Independent Test**: open a file whose notes have release velocities 20 and 110, move one note, export, open the export again: the two notes still end with 20 and 110.

**Acceptance Scenarios**:

1. **Given** a file with a note whose note-off carries 20, **When** the person opens it in the studio or imports it into a project, **Then** the note keeps release velocity 20 and the import report no longer says that release velocity was not kept for it.
2. **Given** that note, **When** the person moves, lengthens or transposes it, **Then** it keeps release velocity 20.
3. **Given** that song, **When** it is saved and opened again, or exported as MIDI, **Then** the note-off of that note carries 20.

---

### User Story 2 - Nothing else changes (Priority: P1)

Songs that never had a release velocity (everything MidiGenesis writes, every chart, every generated or composed note) and every other way of reading a MIDI file (chart commands, decompiling, analysis, reference files) behave exactly as before, byte for byte.

**Why this priority**: delivered songs, chart MIDI exports and funk and industrial scores must not move (lead guard rail).

**Independent Test**: export the existing goldens and pinned songs: their bytes are unchanged; read a file with release velocities through a chart or analysis command: the result is unchanged.

**Acceptance Scenarios**:

1. **Given** a song without release velocities, **When** it is saved or exported, **Then** the stored song and the MIDI bytes are identical to before.
2. **Given** a file with release velocities, **When** a chart, decompile, analysis or reference command reads it, **Then** the result is as before (the release velocities are not taken into those paths).

### Edge Cases

- A note-off with release velocity 64, or a note-on with velocity 0 used as a note-off: nothing is kept (that is the usual end), as today.
- A new note made in the studio or by a generator has no release velocity; it is written with 64.
- Two overlapping notes of the same key: the note that a note-off ends (first in, first out, as today) takes its release velocity.
- A note split or copied: the copy keeps the release velocity; a merged note keeps the value of the note that ends it.
- A damaged file opened as far as it can be read: notes read keep their release velocity the same way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A note MUST be able to hold a release velocity from 1 to 127, or none.
- **FR-002**: Opening a MIDI file in the studio and importing a MIDI file into a project MUST keep each note's release velocity when its note-off carries a value other than 0 and 64.
- **FR-003**: Edits that keep a note (move, lengthen, transpose, change velocity, copy) MUST keep its release velocity.
- **FR-004**: Saving a song MUST store the release velocity of the notes that have one, and opening the saved song MUST restore it; a song without any keeps its stored form exactly.
- **FR-005**: Exporting a song as MIDI MUST write a note's release velocity on its note-off, and 64 for notes without one.
- **FR-006**: The import report MUST name only the release velocities that were not kept; when all are kept, it says nothing about release velocity.
- **FR-007**: Every other reader of MIDI files (chart commands, decompiling, analysis, reference and identity checks) MUST behave as before.

### Key Entities

- **Release velocity**: a note's optional value 1..127 for how fast it ends; absent means the usual end (written as 64).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One round-trip case: a file with release velocities 20 and 110 is imported, one note is edited, the song is saved, opened and exported, and both notes end with 20 and 110.
- **SC-002**: The stored form and MIDI bytes of every existing golden, pinned song and chart export are unchanged (the existing golden and pin checks pass without new goldens).
- **SC-003**: Reading the same file through a chart or analysis path gives the same result before and after.

## Assumptions

- "Imported notes" are the notes of a MIDI file the person opens in the studio or imports into a project; those are the two places where the loss is named today.
- Other readers of MIDI files leave the release velocity out on purpose (guard rail): they never write the person's song.
- Release velocity is not shown or edited in the studio in this feature; it is kept, not designed.
