# Feature Specification: Open a MusicXML score as a song

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1603: AC-4: MusicXML import reads a score into a song; re-importing MidiGenesis's own export reaches a note F1 of at least 0.99, with tied notes joined.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Are compressed .mxl files read? → A: Not yet; the message says to save as .musicxml.
- Q: May a score pull in other files? → A: No. A document type with own declarations and unknown entities are refused.
- Q: Are repeats played out? → A: No. The bars are read once, and the import says so.
- Q: What does a first measure do that is shorter than its bar? → A: It is an upbeat and ends where the bar ends.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My score becomes a song (Priority: P1)

A musician opens a `.musicxml` file where a MIDI or project file can be given, and goes on working with it.

**Why this priority**: scores are the second common form of written music.

**Independent Test**: export a song as a score, open it, compare the notes.

**Acceptance Scenarios**:

1. **Given** a score made by MidiGenesis from a song on a 1/32 grid, **When** it is opened, **Then** at least 99 % of notes agree in pitch, start and length.
2. **Given** a note that is tied over a bar line, **When** the score is opened, **Then** it is one note.
3. **Given** a score with repeats, grace notes or lyrics, **When** it is opened, **Then** each kind that was not taken over is named.

### User Story 2 - A bad file does no harm (Priority: P1)

A musician opens a damaged or hostile file and gets a reason.

**Why this priority**: files come from the internet.

**Independent Test**: open planted bad files.

**Acceptance Scenarios**:

1. **Given** a file with an entity, own declarations, missing tags or endless nesting, **When** it is opened, **Then** it is refused with a reason and a line number, and no other file is read.

### Edge Cases

- Parts that divide the beat differently, such as triplets beside eighths: a common division is used, so every start and length is exact.
- A transposing instrument: the song holds the sounding pitch.
- A score in UTF-16 is refused by that name, not as a damaged file.
- A drum note without a MIDI key is left out and named.
- No dynamics: velocity 80.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The program MUST read plain partwise MusicXML into a song with parts, notes, ties, meter, key, tempo, dynamics, articulations and chord symbols.
- **FR-002**: Notes joined by ties MUST become one note.
- **FR-003**: What is not taken over MUST be listed with part and bar.
- **FR-004**: Own document types, unknown entities, encodings other than UTF-8 (also a file in UTF-16 without a declaration), files over 64 MB and nesting over 64 levels MUST be refused.
- **FR-005**: `.musicxml` and `.xml` MUST be accepted by every `midigenesis` command that takes a MIDI file as its song, also by `lanes export`, `lanes album` and `adherence`. The studio commands and the window are not part of this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Note F1 is at least 0.99 on own exports.
- **SC-002**: 0 tied notes are read as two.
- **SC-003**: All planted bad files are refused.

## Assumptions

- The window's import menu is changed by another feature; this one adds no menu entry.
