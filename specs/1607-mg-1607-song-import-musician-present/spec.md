# Feature Specification: The import tells the musician what it did, in numbers and places

**Feature**: MG-1607 | **Created**: 2026-12-22 | **Status**: Draft
**Source**: CAP-0222 (source units CX013-0153, RR02-0008, RR28-0006, RR05-0025, CX012-0069, P-E-0040, RR08-0007, RR01-0002). Nearest: MG-1107,
MG-1102, MG-617, MG-876, MG-879 (implausible values), MG-1604 (lenient losses), MG-3525 (reader limits).

## Background

When a musician imports a song, the import makes choices and leaves things out. Several of those are already said (implausible tempos since MG-879,
reader limits since MG-3525, the bass found by register), others are not, or are said without the numbers a person needs: a zip file gets a generic
"cannot tell the source format"; dropped events are summed per code; some limit messages say "exceeds limit" with no values; the key, meter and
spelling the song is read with are never shown. This feature makes each of these explicit and holds each with a named test.

Ledger map: AC-1 is US1, AC-2 (with the merged AC-4 and AC-8) is US2, AC-3 is US3, AC-5 is US4, AC-6 is US5, AC-7 is US6.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Is the notation note shown on every import? → A: No; only when the estimate is asked for (`--estimate`, the studio's "Develop an idea"), so an import without it gives the same report as before
- Q: Where does the musician read the report by kind? → A: In `midigenesis_ws import` output, as text lines and as the `import_report` field of `--json`; the studio display is a split for the studio window slot
- Q: Which limit refusals does FR-006 cover? → A: Those that today lack a number: `audio.too_long` (both renderers), `io.too_large` of a project file, `score.too_many_events`, and the three `musicxml.too_large` refusals; the MIDI reader limits already carry both numbers and are held by the test
- Q: What is a duplicate controller event? → A: A controller event with the same channel, tick, controller number and value as the previous controller event of that channel; it is kept (folded 0)

## User Scenarios & Testing

### User Story 1 - A zip file says what to do (Priority: P1)

A musician imports a zip file (a folder of MIDI files zipped, or a compressed score). The import refuses with a message that names it a zip archive
and says what to do; nothing else changes.

**Why this priority**: a generic refusal leaves the person stuck. **Independent Test**: import a zip with each extension (.zip, .mid renamed, .mxl).

**Acceptance Scenarios**:

1. **Given** a file that starts with the zip signature, whatever its extension, **When** it is imported into a new folder, **Then** the import
   refuses with code `ws.import.zip` and a message saying it is a zip archive, to unzip it and import each `.mid`, `.musicxml`, `.mgproj` or `.mgl`
   file, and that a `.mgarchive` is opened with `midigenesis_ws restore`.
2. **Given** an existing song folder, **When** a zip is imported into it or next to it, **Then** the existing song's files are byte-identical before
   and after, and no new folder is left behind.

### User Story 2 - The report names each kind of event (Priority: P1)

After import the musician reads, per kind of event, how many were kept, folded and dropped, and where each dropped one was.

**Why this priority**: AC-2, which also holds AC-4 and AC-8. **Independent Test**: import a made file with SysEx, two kinds of unsupported meta
event, pitch bends, duplicate controller events and an unmatched note-off.

**Acceptance Scenarios**:

1. **Given** such a file, **When** it is imported, **Then** the report has one line per kind present: controller events, duplicate controller
   events, pitch bends, SysEx messages, each unsupported meta type by number, unmatched note-offs, zero-length notes, notes closed at the track end;
   each line gives kept, folded and dropped counts. The closed list of kinds, in this order: controller, controller_duplicate, pitch_bend,
   channel_pressure, poly_pressure, program_change, sysex, meta_<type> (one per meta type number), unmatched_note_off, zero_length_note,
   dangling_note_on; only kinds present are listed.
2. **Given** a dropped item, **Then** it is listed with its file track (1-based) and tick, at most 20 per kind and then "and N more".
3. **Given** any file, **Then** the song made is the same with and without reading the report.

### User Story 3 - Implausible tempo with its value and tick (Priority: P2)

**Independent Test**: import a file with a tempo of 2000 BPM at tick 960.

**Acceptance Scenarios**:

1. **Given** that file, **Then** the import says `import.tempo_out_of_range at track 1 tick 960: value <us> us/quarter (2000 BPM); ...` and the
   tempo is kept as written, not clamped.

### User Story 4 - The notation the song is read with is shown (Priority: P2)

**Independent Test**: import a fixture without a key signature, in D minor, 3/4, with the estimate asked for; compare the shown values to the
fixture's.

**Acceptance Scenarios**:

1. **Given** that fixture imported with the estimate, **Then** an import note shows key D minor (estimated from the notes; the file names none),
   meter 3/4 (from the file) and spelling flats (from the key), and the song's own key stays undeclared.
2. **Given** a file with a key signature, **Then** the note shows that key as "from the file".

### User Story 5 - Limit errors give the value and the limit (Priority: P2)

**Acceptance Scenarios**:

1. **Given** any import or render that stops on a limit, **Then** its message gives the actual value and the limit with units (for example
   "render lasts 1250 seconds, limit 1200 seconds").

### User Story 6 - The lowest track is proposed as bass and it counts for the key (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a file with no bass instrument and one track playing one low note at a time, **When** it is imported, **Then** that track is the bass
   and the import note says so.
2. **Given** that song, **Then** the weighted key estimate with that track as bass differs from the estimate with the track's role set to other, in
   the way the bass weight makes it.

### Edge Cases

- A zip with no files (it starts with the end-of-archive signature) is still `ws.import.zip`; an empty file is not a zip and keeps today's error.
- A kind with nothing dropped still shows its kept count.
- A message whose actual value is unknown (a stream without a size) says "more than <limit>".

## Requirements

### Functional Requirements

- **FR-001**: A file starting with a zip signature (`PK\x03\x04`, or `PK\x05\x06` for an empty archive) MUST be refused by `midigenesis_ws import` with `ws.import.zip` and the actionable message of
  US1, before any folder is created; existing songs MUST be untouched.
- **FR-002**: The import report MUST give, per event kind present, kept, folded and dropped counts, and for each dropped item its file track
  (1-based) and tick (at most 20 per kind, then "and N more"); kinds MUST NOT be summed into one number. It MUST appear in `midigenesis_ws import` text output and as `import_report` in `--json`.
- **FR-003**: Reading the report MUST NOT change the song; the song made by an import is the same as before this feature.
- **FR-004**: An implausible tempo MUST be reported with its value and tick and kept as written.
- **FR-005**: Only with the estimate asked for, the import MUST show the key, meter and spelling the song is read with, each with its source (the file,
  estimated, default); the shown values MUST NOT be written into the song.
- **FR-006**: The limit refusals `audio.too_long`, `io.too_large` (project file), `score.too_many_events` and `musicxml.too_large` (3 cases) MUST
  give the actual value and the limit, with units; the MIDI reader limit refusals keep their values.
- **FR-007**: The lowest-register single-line track MUST be set as bass with a note when no track has a bass program, and the weighted key
  estimate MUST count it with the bass weight.
- **FR-008**: Stored projects MUST open and replay unchanged; nothing new is stored.

### Key Entities

- **Import report line**: kind, kept, folded, dropped, dropped places (track, tick).
- **Notation note**: key, meter, spelling, each with its source.

## Success Criteria

- **SC-001**: 3 of 3 zip variants are refused with the actionable code; 0 bytes of an existing song change.
- **SC-002**: The planted file's report has one line for each kind it contains (at least 7 distinct kinds, two of them meta types) with correct counts, and every dropped item has a place.
- **SC-003**: The implausible tempo line gives value and tick, and the song's tempo equals the file's.
- **SC-004**: The notation note matches the fixture in 3 of 3 values.
- **SC-005**: 100% of the listed limit refusals carry both numbers; five are proven by the test, the project-file case (256 MB limit) by review.
- **SC-006**: The key estimate differs between bass and other roles for the fixture.

## Assumptions

- Folding is not added: the import keeps every controller event as today, so "folded" is 0 for every kind until a later id folds something; the
  count is still shown (FR-002 shape).
- The studio's display of the report is a split for the studio window slot.
- The feature is over 3 h and is split into three parts on one branch: part A (US1, US3, US5), part B (US2), part C (US4, US6); see plan §Splits.
- Tests are offline and make their files in memory or in a temporary folder; no provider call or spend.
