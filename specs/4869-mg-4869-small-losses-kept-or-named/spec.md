# Feature Specification: Small losses of an import, a chart and a restore are kept or named

**Feature Branch**: `feat/mg-4868-4870-files-true`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4869: "smaller losses are kept or named: a pedal pressed just as a note ends, silence at the end, UTF-16 and Japanese names, the
copyright line, keys with 7 flats or sharps, gaps above 268 million ticks; chart-import with Latin-1 text and names changed without listing
them; a control character in a track name that makes MusicXML invalid; very large numbers in charts that wrap around; a failed
restore --into that leaves a folder blocking the next try."

## Background

Research found these faults with made-up files (R286 findings 3, 4, 5, 7 and 8; R290 findings 1 and 6 to 10). Each ends with exit 0 and no
word, except the last, which ends with an error and blocks the next try.

| Fault | Today |
|---|---|
| Pedal down at the tick where a note ends, after the end in the file | the exported file has the pedal first, so the note sounds on |
| Silence after the last note | the exported file is shorter |
| Names in UTF-16 or Shift JIS | read letter by letter as if they were Latin-1: unreadable |
| Copyright line | read, not written by an export |
| Keys with 6 or 7 flats, or 7 sharps | exported with the other spelling (A flat minor as 5 sharps) |
| More than 268,435,455 ticks without an event | the gap is cut, and what follows comes too early |
| `chart-import` with Latin-1 names | a chart that is not valid text; the next export shows replacement signs |
| `chart-import` with `;`, `"`, `//`, `# ` or a long name | the name is changed, and the report doesn't say so |
| Control character in a track name | `score.musicxml` can't be opened |
| `METRE 4294967300/4`, `@4294967386` or such a length in a chart | another number is used |
| `restore --into "song "` | fails, and leaves a folder `song` that blocks the next try |

## Clarifications

### Session 2026-12-25

Answered with documented defaults in an autonomous run; each is reversible.

- Q: Is the pedal case repaired in the written file or named? → A: Named. A repair would change the bytes of stored songs.
- Q: From when on is silence at the end named? → A: When the file lasts at least one bar beyond the bar in which its last kept event lies; shorter rests are usual
  in files of other programs.
- Q: Does the import write the copyright line into exports from now on? → A: No. The bytes of stored songs stay; a note tells the person.
- Q: Which chart numbers are refused? → A: Those outside -1,000,000 to 1,000,000. No musical number of a chart comes near this, and sums of such numbers can't wrap.
- Q: Does a refused restore name change on every system? → A: Only where the system itself drops the blank or point. Elsewhere such a name is valid.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An import says what it could not keep (Priority: P1)

A person imports a MIDI file, or exports one with `midigenesis export`. Names in UTF-16 come in with the right letters. What the song can't
keep is named in the import report.

**Why this priority**: These are the person's own files, and today nothing says that something is missing.

**Independent Test**: Import made-up files with one of the losses each and read the report.

**Acceptance Scenarios**:

1. **Given** a file whose pedal goes down at the tick of a note end, after that end, **When** it is imported, **Then** a line that begins with
   `lost:` gives the number of such places and says that these notes sound on in an exported file.
2. **Given** a file whose end mark stands two bars after the bar in which its last event lies, **When** it is imported, **Then** a line that begins with
   `lost:` says that 2 bars of silence at the end are not kept.
3. **Given** track names, a marker and a title in UTF-16, with or without a byte order mark, in either byte order, **When** the file is
   imported, **Then** the song has the names as they were written.
4. **Given** a track name in Shift JIS, **When** the file is imported, **Then** a line that begins with `lost:` says how many texts seem to be in that
   encoding and came in with wrong letters.
5. **Given** a file with a copyright line, **When** it is imported, **Then** a note shows the line and says that an exported MIDI file won't hold it.
6. **Given** a file in A flat minor (7 flats), C sharp major (7 sharps) or G flat major (6 flats), **When** it is imported, **Then** a note names the
   signature of the file and the one that an export writes, and says that the sound is the same.
7. **Given** any of these files, **When** `midigenesis analyze` reads it, **Then** its output is today's, byte for byte.
8. **Given** a song that MidiGenesis exported, **When** the file is imported again, **Then** none of these lines appears.

---

### User Story 2 - A long gap keeps its length (Priority: P3)

**Why this priority**: The notes after the gap come too early, but real songs hardly have 68 minutes of silence.

**Independent Test**: Write a made-up song with a gap of 500,000,000 ticks and read it.

**Acceptance Scenarios**:

1. **Given** two notes with 500,000,000 ticks between them, **When** the song is written as MIDI and read again, **Then** both notes stand at
   their ticks, and the reading names no unknown event.
2. **Given** a song without a gap above 268,435,455 ticks, **When** it is written, **Then** its bytes are today's.

---

### User Story 3 - A chart from a MIDI file has readable names, and changed names are listed (Priority: P1)

**Why this priority**: "Grüße" becomes unreadable on the way through the chart, with exit 0.

**Independent Test**: Run `chart-import` with made-up files and read chart and report.

**Acceptance Scenarios**:

1. **Given** a title, a marker and a track name in Latin-1 or UTF-16, **When** the file becomes a chart, **Then** the chart is valid UTF-8 and has the
   letters as written, and an export of the chart has them too.
2. **Given** a marker `A; "B"`, **When** the file becomes a chart, **Then** the report lists the name as it was and as it is, and the command says how many
   names were changed.
3. **Given** a name with blanks around it only, **When** the file becomes a chart, **Then** nothing is listed.
4. **Given** a file whose names need no change, **When** it becomes a chart, **Then** chart and report are today's, byte for byte.

---

### User Story 4 - A score with odd names can be opened (Priority: P2)

**Independent Test**: Export a made-up song whose track name holds a control character, and read the file with the program's own reader.

**Why this priority**: The whole score is lost for other programs, but control characters in names are rare.

**Acceptance Scenarios**:

1. **Given** track, title and section names with characters that XML forbids, or with bytes that are no valid text, **When** the song is exported as
   MusicXML, **Then** the file holds no forbidden character and is valid UTF-8, and the readable letters of the name are there.
2. **Given** names without such characters, **When** the song is exported, **Then** the bytes are today's.

---

### User Story 5 - A number too large for a chart is refused (Priority: P3)

**Independent Test**: Read made-up charts with one such number each.

**Why this priority**: The chart plays with another number, but nobody types such numbers by intent.

**Acceptance Scenarios**:

1. **Given** a chart with `METRE 4294967300/4`, `@4294967386`, a note length of 4294967300, a place `1:4294967300`, `PUMP 4294967300` or
   `up=4294967300`, **When** it is read, **Then** an error names the line and the number, and no MIDI file is written.
2. **Given** any chart whose numbers lie within 1,000,000, **When** it is read, **Then** the result is today's.

---

### User Story 6 - A restore that can't succeed leaves nothing (Priority: P2)

**Independent Test**: Run `restore --into "song "`, then `restore --into song`.

**Why this priority**: The second, right command is refused because of what the first one left.

**Acceptance Scenarios**:

1. **Given** a backup or an archive, on a system that drops a blank or a point at the end of a name, **When** the person restores into `song ` or `song.`,
   **Then** the command refuses before it writes, says why, and no folder is there; a restore into `song` then works.
2. **Given** the same names, **When** the person runs `create` or `import --into`, **Then** the same refusal comes and no folder is made.
3. **Given** a system that keeps such names, **When** the person uses them, **Then** the commands work as today.

### Edge Cases

- A pedal that is already down at the note end, or goes down one tick later: nothing is named.
- A file that ends inside or at the end of the bar of its last event: nothing is named. A file with markers after the last note keeps its length by its
  last section, as today, and nothing is named.
- UTF-16 without a byte order mark is recognized when every letter is a plain one (a zero in every second byte, at least two letters). Japanese in
  UTF-16 without a mark can't be told from other text and stays as today.
- A Latin-1 name such as "Übung" or "é" is not taken for Shift JIS.
- The same key signature in every track: one note, not one for each track.
- A name of which nothing is left for the chart: the default name is used, and the old name is listed.
- `song` exists already: the refusal for an existing folder comes as today.
- A target folder that is a link: its name is not judged by the place it leads to.
- A chart line whose lengths add up to more than 1,000,000 steps: refused like one large number.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person's own import (song folder, studio window, re-import) and `midigenesis export` MUST name in the import report: pedal places
  as in story 1, silence at the end in bars, texts that seem to be Shift JIS, the copyright line, and a key signature that an export spells differently.
- **FR-002**: The first three MUST be reported as losses, the last two as notes.
- **FR-003**: The same imports MUST read UTF-16 names, markers, title and copyright line with their letters.
- **FR-004**: Reading a MIDI file for analysis, scoring, checks and the `studio` commands MUST give today's song and report, byte for byte.
- **FR-005**: A written MIDI file MUST keep gaps above 268,435,455 ticks. The added empty text events MUST NOT be named when the file is read again. Every other file
  MUST keep its bytes.
- **FR-006**: `chart-import` MUST read names as UTF-8, UTF-16 or Latin-1 and write valid UTF-8, and MUST name texts that seem to be Shift JIS.
- **FR-007**: `chart-import` MUST list each name that it changed, other than blanks around it, with the old and the new text in the report, and MUST say the
  number of changed names in its output.
- **FR-008**: MusicXML MUST hold only characters that XML allows, as valid UTF-8.
- **FR-009**: The chart reader MUST refuse a number outside -1,000,000 to 1,000,000, except the seed and numbers that have their own range, and a pattern line longer
  than 1,000,000 steps, with an error that names the line.
- **FR-010**: `restore`, `create` and `import` MUST refuse a target whose last name the system would change, before anything is made, and say so.
- **FR-011**: The guide MUST name the new report lines and these rules.

### Key Entities

- **Import report line**: code, text, and whether it is a loss or a note.
- **Changed name**: the old text, the new text and the kind of name (title, section, lane).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the 11 faults of the background table is either gone or named in the output, shown by one test each with a made-up file.
- **SC-002**: All tracked MIDI files, charts and stored songs of the repository give the bytes that they gave before.
- **SC-003**: Every protected hash and golden file is unchanged.
- **SC-004**: For each fault, a plant that brings it back makes a named test fail.

## Assumptions

- The order "controllers before note ends" in written files stays, because changing it would change the bytes of stored songs. So the pedal case is named, not kept.
- The copyright line isn't written into exported files for the same reason, and because whether to pass on such a line is the person's decision.
- The program doesn't get a table for Shift JIS; the person learns that the names are wrong.
- `midigenesis validate` keeps today's lines.
- Titles that are tidied or cut in song folders (R286 finding 6) aren't part of this feature.

## Dependencies

- MG-4868 (the switch for the person's own import), MG-3729 (name rules of a chart), MG-1604 (loss lines), MG-4870 (output rules).
- Neighbours: MG-4747 changes `create` and `import`; MG-4724 and MG-3921 change the MIDI import.
