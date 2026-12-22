# Feature Specification: Album cue sheet and transitions proof (MG-3107)

**Feature Branch**: `feat/r7-g146-album`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3107 (review c E-IDEA-0017): "A 3-track album yields two transition previews and a cue sheet whose start times equal the cumulative track lengths; planted run where it does not (test must reject)." Builds on MG-2204's album cue sheet and transition preview.

## Clarifications

### Session 2026-12-22

- Q: How is each song's length measured independently of the cue sheet? → A: From the song's own notes: the latest note end converted to seconds through that song's own tempo changes, rounded to the millisecond (lead decision, reversible).
- Q: Which written form of the cue sheet does the check read, and how are planted runs made? → A: The JSON cue sheet; the CSV must have the same number of rows. Planted runs are edited copies of the real written files in the temporary folder (lead decision, reversible).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cue sheet start times add up (Priority: P1)

A musician preparing a three-song album for playback writes the cue sheet with no gaps and relies on each song starting exactly where the songs before it end.

**Why this priority**: A wrong start time puts a song in the wrong place on the master; this is the core claim of the idea.

**Independent Test**: Test `cli.studio.album_cue_cumulative` writes the cue sheet of a three-song album with a gap of 0 seconds and compares every start time with the sum of the lengths of the songs before it, each length measured from that song on its own.

**Acceptance Scenarios**:

1. **Given** a three-song album, **When** the cue sheet is written with a gap of 0, **Then** it has three rows in album order and song 1 starts at 0, song 2 at length(1), song 3 at length(1) + length(2), to the millisecond.
2. **Given** the same cue sheet with one start time shifted by one millisecond, **When** it is checked, **Then** the check rejects it and names the row.
3. **Given** the same cue sheet with two rows swapped, **When** it is checked, **Then** the check rejects it.

### User Story 2 - Two transition previews (Priority: P2)

The musician previews both joins of the album: song 1 into song 2, and song 2 into song 3, as MIDI and as an offline audio render.

**Why this priority**: The previews are how the joins are heard before mastering; a three-song album has exactly two.

**Independent Test**: The same test writes the transition from position 1 and from position 2 into a temporary folder, each with its offline audio render, and checks that both previews exist, name the right pair of songs and contain notes of both songs.

**Acceptance Scenarios**:

1. **Given** a three-song album, **When** the transitions from positions 1 and 2 are written with audio, **Then** two previews exist (1 to 2, 2 to 3), each with a MIDI file, an audio file and a report naming its two songs.
2. **Given** a run where one of the two previews is missing, **When** it is checked, **Then** the check rejects it.

### Edge Cases

- A transition from position 3 (no next song) is refused by the existing command; the check expects that refusal, so a third preview cannot be made.
- The album is left unchanged by both commands (head revision identical before and after).
- The audio files are written only in a temporary folder and are never kept in the repository.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The proof MUST build a three-song album and write its cue sheet with a gap of 0 seconds.
- **FR-002**: Every song's length MUST be measured from that song alone (its latest note end through its own tempo), not read back from the cue sheet.
- **FR-003**: The check reads the JSON cue sheet (the CSV MUST have the same number of song rows) and MUST accept the cue sheet only when it has one row per song in album order and every start time equals the sum of the lengths of the songs before it, to the millisecond, and the total equals the sum of all lengths.
- **FR-004**: The proof MUST write the transition previews from positions 1 and 2, each with its offline audio render, into a temporary folder.
- **FR-005**: The check MUST accept the previews only when exactly the two joins (1 to 2, 2 to 3) exist, each with its MIDI, audio and report files, the report naming its two songs and counting notes from both.
- **FR-006**: The check MUST reject three planted runs, made as edited copies of the real written files: one start time shifted by one millisecond, two rows swapped, and one transition preview missing.
- **FR-007**: The proof MUST change no product behaviour: no new command, option, output field or metric registry row, and the album MUST be unchanged.
- **FR-008**: The proof MUST be offline and deterministic: no provider, no spend, no download, the same files on a second run.

### Key Entities

- **Cue sheet**: one row per song with position, start time and length, plus the total.
- **Transition preview**: the end of one song, a gap and the start of the next, as MIDI, audio and a report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 start times equal the cumulative lengths exactly.
- **SC-002**: 2 of 2 transition previews exist with MIDI, audio and report.
- **SC-003**: 3 of 3 planted runs are rejected.
- **SC-004**: A second run writes byte-identical cue sheet and preview files.

## Assumptions

- MG-2204's cue sheet and transition commands are on main and are reused as they are.
- "Length" follows MG-2204's rule (latest note end, rounded to the millisecond); the proof measures it independently from each song's notes and tempo.
- The existing offline renderer is the audio source; no other renderer and no REAPER.
