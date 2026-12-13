# Feature Specification: An opened MIDI file is titled from its track name or its file name

**Feature**: MG-1657 | **Created**: 2026-12-12 | **Status**: Draft
**Source**: CAP-0236, AC-5. Nearest: MG-017 (MIDI import), MG-1075 (File > Import MIDI), MG-2234 (the same way of opening a file).

## Background

A song made from a MIDI file is called "Untitled" when the file is of format 0 or its first track has no name. The Studio uses the file
name instead and ignores a name inside the file. So one file has three possible titles, depending on where it is opened.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which name wins when the first track has several? → A: The last one that is not blank, as today for format 1
- Q: Does the Studio still use the file name first? → A: No; the same rule everywhere, so the name in the file wins
- Q: What if the first track is called after its instrument? → A: It is the title; the person can rename the song
- Q: Who hashes the title? → A: The stored version and its score hash contain it; nothing stored is recomputed

## User Scenarios & Testing

### User Story 1 - The song has its name (Priority: P1)

A musician opens a MIDI file and finds the song under the name the file carries.

**Why this priority**: an "Untitled" song cannot be found again in a library.

**Independent Test**: open files with and without a track name and read the title.

**Acceptance Scenarios**:

1. **Given** a file whose first track is named, in format 0 or 1, **When** it is opened, **Then** the song has that name.
2. **Given** a file without such a name, **When** it is opened, **Then** the song has the name of the file without its extension.
3. **Given** a file brought back into an existing song as a new version, **When** it is stored, **Then** the song keeps its own title.

### Edge Cases

- A name of blanks only, or "Untitled" in any case (what MidiGenesis itself writes for a song without a title), counts as no name.
- Letters written in the older Latin-1 encoding are shown as letters. This also holds for the names of tracks and sections, because a
  song with unreadable letters cannot be opened again after saving.
- Control characters are left out. A title longer than 200 bytes is cut between two letters.
- A dot inside the file name stays: "take.2.mid" gives "take.2".

## Requirements

### Functional Requirements

- **FR-001**: The title MUST be the name of the first track of the file, in format 0 and 1; with several names there, the last one that is not
  blank, as the plain reader does for format 1.
- **FR-002**: Without such a name the title MUST be the file name without its last extension.
- **FR-003**: Blank names and "Untitled" in any case MUST count as no name.
- **FR-004**: The title MUST be valid UTF-8 without control characters and at most 200 bytes long. Names of tracks and sections that are not valid
  UTF-8 MUST be read as Latin-1.
- **FR-005**: The rule MUST be the same in the Studio, in the command line's MIDI input and in the import into a song folder. A file that becomes
  a new version of a song MUST NOT change that song's title.

### Key Entities

- **Title**: the name of a song, part of its stored content.

## Success Criteria

- **SC-001**: 100% of the opened test files have a title that is neither empty nor "Untitled".
- **SC-002**: The same file has the same title in all places where it can be opened.

## Assumptions

- The first track's name is the title also when that track holds notes; the MIDI standard calls it the name of the sequence.
- The title is part of the stored song and of its content hash. Songs that are already stored are not read again and keep title and hash. Only
  new imports of a file without a name, and of format 0 files, get another hash than before.
- The plain reader of the scoring tools keeps its titles.
