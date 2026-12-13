# Feature Specification: Open a slightly damaged MIDI file and count what was lost

**Feature**: MG-1604 | **Created**: 2026-12-12 | **Status**: Draft
**Source**: CAP-0220 part 5, AC-5. Nearest: MG-017 (MIDI import), MG-1601 (limits), MG-1657 (opening a file).

## Background

The MIDI reader refuses a whole file for one wrong chunk length, although all notes may be readable. Such files exist: a program crashed while
writing, or a tool counted wrongly. A note without an end is already closed at the end of its track and reported as
`import.dangling_note_on`.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where does a track end when its length is wrong? → A: At its end mark, or before the next track header
- Q: Does the mode repair the file? → A: No; the file is only read, and the song is a new one
- Q: Does the Studio ask for every file? → A: No; only when the strict reader refuses and notes can be read
- Q: Which commands take the option? → A: validate and the import into a song folder; the others stay strict

## User Scenarios & Testing

### User Story 1 - Rescue the notes (Priority: P1)

A musician has only a damaged copy of a song. They say that the file may be damaged, and get all notes that can be read, with a list of what was lost.

**Why this priority**: today the whole file is lost.

**Independent Test**: damage a good file in one way at a time, open it in the lenient mode, and compare notes and losses.

**Acceptance Scenarios**:

1. **Given** a file with a wrong chunk length, **When** it is opened in the lenient mode, **Then** all its notes are there and the wrong length is reported.
2. **Given** a file that ends in the middle of a track, **When** it is opened in the lenient mode, **Then** the notes before that place are there, a note that
   was still sounding ends at the end of the track, and the report counts the closed notes (`midi.open_note_closed`) and the bytes that were not read.
3. **Given** the same files, **When** they are opened without the lenient mode, **Then** they are refused exactly as before.

### User Story 2 - The Studio asks (Priority: P2)

A musician imports a damaged file in the Studio. The Studio says that it is damaged, lists the losses, and asks whether to open what could be read.

**Why this priority**: the command line alone does not help most people.

**Independent Test**: import a damaged file, cancel, import again and agree.

**Acceptance Scenarios**:

1. **Given** a damaged file with readable notes, **When** it is imported, **Then** a question lists the losses; Cancel is the default and leaves the song unchanged.
2. **Given** the person agrees, **When** the song opens, **Then** the status line counts the losses.

### Edge Cases

- A file over a limit is refused in the lenient mode too, with the same message. The limits also hold for tracks that are found again.
- A file that is not MIDI, of format 2, or with a time division the reader does not support is refused in both modes.
- No channel event can be read: refused with the error of the strict reader, and no question is asked.
- The header names fewer tracks than the file has: the lenient mode reads the others too, and reports the difference.
- A good file gives the same song in both modes and no loss.
- Bytes between two tracks that belong to no chunk are skipped and counted.

## Requirements

### Functional Requirements

- **FR-001**: The lenient mode MUST be chosen by the person each time; without it every file MUST be accepted or refused as before.
- **FR-002**: The lenient mode MUST recover from: a wrong chunk length, a track that stops being readable, a track without an end mark, a wrong number
  of tracks or a wrong length in the header, and bytes between chunks.
- **FR-003**: A note that is open at the end of its track MUST be closed there, and the number of such notes MUST be reported as `midi.open_note_closed`. The
  existing `import.dangling_note_on` stays.
- **FR-004**: Every loss and every repair MUST be reported with a code, the track where there is one, the place in the file and a count: notes closed, bytes not
  read, tracks more or fewer than the header says, or 1 for a repair that loses nothing.
- **FR-005**: The limits of the reader MUST hold unchanged in the lenient mode.
- **FR-006**: The command line MUST offer the mode as `--lenient` in `validate` and in the import into a song folder, and print the losses. There the option is
  refused for a source that is not a MIDI file.
- **FR-007**: The Studio MUST ask before it opens a damaged file, list the losses, and change nothing when the person cancels.

### Key Entities

- **Loss**: code, message, track, place in the file, count.

## Success Criteria

- **SC-001**: For each kind of damage in FR-002 all notes before the damage, and all notes of the other tracks, are in the song.
- **SC-002**: In 100% of the damaged test files there is at least one loss; in the undamaged ones there is none.
- **SC-003**: 100% of the damaged test files are still refused without the mode.

## Assumptions

- The mode is an opt-in and the existing code of the closed note is kept, by the lead's decision of 2026-12-12.
- Importing a file as a new version of a song stays strict: a damaged file must not silently replace good notes.
- The reader does not guess notes; it reads up to the first event it cannot read and goes on with the next track.
