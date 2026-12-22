# Feature Specification: MG-1525 the export drop report lists each difference under its own file

**Feature Branch**: `feat/r7-g092-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1525 (CAP-0173 part 4, export drop report). AC-4: each item in the export drop report names
only its own target file and events, so a drop in score.musicxml is never listed under the MIDI file. Test
backlog.cap_0173.ac04_drop_report_per_file [fail: drop items for one file are also listed under another file]."

## Clarifications

### Session 2026-12-22

- Q: Which kinds belong to which file, given that a key change can be a difference of both the MIDI files and the score? → A: score-only kinds are tempo_change, overlap_truncated, percussion_track, microtiming, controllers, velocities, chord_symbol, legato and top_voice_accent; MIDI-only kinds are same_pitch_overlap and muted_track (the MIDI files leave muted tracks out); key_change may be listed under either, once per file that wrote it.
- Q: Which MIDI items are checked against the notes of their file? → A: every same_pitch_overlap item: its track (the part, named by trackName in tracks/<part>.mid), tick and pitch must be a note-on in that file; key_change items are checked for a key signature event at their tick in that file.
- Q: Which score item does the planted fault relabel? → A: the first controllers item, relabelled as full_composition.mid; the check must fail and name it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A musician reads which file lost what (Priority: P1)

A musician exports a song as a bundle (`midigenesis export`, the studio's export) and opens the export drop report
(`export_report.json`). The song has differences that only the MIDI files have (a same-pitch overlap the writer shortened,
a mode written as the key signature of its parent scale) and differences that only the score has (controller events the
score cannot hold).

**Why this priority**: a musician who sees a score loss listed under the MIDI file would look for a problem in the file
they import into the DAW, where there is none.

**Independent Test**: `backlog.cap_0173.ac04_drop_report_per_file`.

**Acceptance Scenarios**:

1. **Given** the song above exported as a bundle, **When** the drop report is read, **Then** every item for a MIDI file
   (`full_composition.mid`, `tracks/*.mid`) is of a kind a MIDI file can have, and every item for `score.musicxml` is of
   a kind only the score has.
2. **Given** the same report, **When** each MIDI item that names a track, tick and pitch is compared with the MIDI file it
   names, **Then** that file holds a note of that pitch starting at that tick on that track.
3. **Given** the same report, **When** the items are counted per file, **Then** the counts add up to the report's total.
4. **Given** a copy of the report in which one score item is relabelled as `full_composition.mid` (planted fault),
   **When** the same rules are applied, **Then** the check fails and names that item.

### Edge Cases

- One overlap is fixed in both `full_composition.mid` and the part's own `tracks/<part>.mid`: it is listed once under
  each of those two files (each file has its own fix) and under no other file.
- A key change is written to every MIDI file that carries the conductor events: it is listed under each such file, never
  under the score.
- A song without any difference gives an empty item list for every file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every item of the export drop report MUST name exactly one target file, the file the difference was made in. The same
  difference made in two files (for example an overlap fixed in the full file and in the part's file) is two items, one
  per file.
- **FR-002**: Items of a MIDI file MUST NOT be of a score-only kind and items of `score.musicxml` MUST NOT be of a
  MIDI-only kind (lists in the Clarifications); `key_change` may be listed under each file that wrote it.
- **FR-003**: A `same_pitch_overlap` item MUST refer to a note of that pitch at that tick in that file, and a `key_change`
  item of a MIDI file to a key signature event at its tick in that file.
- **FR-004**: The number of items per target MUST add up to the report's total.
- **FR-005**: The exported files and the format of export_report.json MUST stay unchanged.

### Key Entities

- **Drop item**: target file, kind, disposition, track, tick, pitch, detail (MG-648).
- **Target file**: `full_composition.mid`, `tracks/<part>.mid`, `variations/<name>.mid` or `score.musicxml`.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted song, at least 1 MIDI-only item and at least 1 score-only item are present, and 0 items sit
  under a file of the other kind.
- **SC-002**: 100% of the MIDI items with a note place match a note of their own file.
- **SC-003**: Per-file counts sum to the total in 1 of 1 report.
- **SC-004**: The planted relabelled item is caught (1 of 1).

## Assumptions

- The report already gives each item a target (MG-648, MG-2614); this feature proves the per-file rule with its own test
  and changes no product code unless the proof finds an item under the wrong file.
- The kinds of each writer are read from the report contract of MG-648 (`include` comment of the drop item).
- Offline only; no provider, no audio.
