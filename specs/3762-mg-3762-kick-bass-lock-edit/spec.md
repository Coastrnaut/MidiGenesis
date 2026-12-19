# Feature Specification: kick/bass lock as an edit that never drops notes

**Feature Branch**: `feat/mg-3743-3763-genre-gen`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3762 (Music suggestion MS-32, owner decision 306; predecessor MG-3714). Source: Music's writing
test drive of build f720663c14, finding S5: the kick/bass lock exists only as `generate --kick-bass`; it is not available
for MGL songs or charts, and it reached 49% of bass onsets on a kick by thinning the bass from 240 to 146 onsets instead
of moving notes onto the kick. `bass-lag` measures only a constant lag.

## Background

A tighter bass/kick pocket is a common revision ("lock the bass to the kick"). Today it can only be asked for when a song
is generated, and it removes bass notes. Music needs it as an edit of an existing song (a delivered MIDI file, a project
or a chart) that keeps every bass note.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: How are the bass and drum tracks named? → A: by track name; for a chart input also by lane code (BASS, KICK), the
  naming the chart commands use (FR-001).
- Q: How is the output format chosen? → A: by the output file's extension: `.mid`, `.mgproj`, or `.mgchart` (which
  needs `--dialect`); any other extension is a usage error (FR-001, FR-008).
- Q: Is the window measured from the bass onset to the kick in either direction? → A: yes, |bass onset - kick| <=
  window; a bass onset may move earlier or later (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lock the bass to the kick on an existing song (Priority: P1)

Music runs the kick lock on a finished song, naming the bass track and the drum track and a window. Bass notes that start
within the window of a kick move onto that kick; every bass note is kept; nothing else changes. The command reports how
many bass onsets sat on a kick before and after.

**Why this priority**: S5; the edit is the whole feature.

**Independent Test**: a planted groove (kick on beats 1 and 3, bass onsets 20 ticks after beat 1, 200 ticks after beat
2, and exactly on beat 3) locked with a 30-tick window.

**Acceptance Scenarios**:

1. **Given** the planted groove and window 30 ticks, **When** the lock runs, **Then** the bass onset 20 ticks after beat
   1 starts on beat 1 and the onset on beat 3 stays (AC-1).
2. **Given** the same run, **When** the result is read, **Then** the bass note count is unchanged and every bass pitch
   and velocity is unchanged (AC-2).
3. **Given** the same run, **When** the result is read, **Then** the bass note 200 ticks after beat 2 (outside the
   window), every drum note and every other track are byte-for-byte the same as before (AC-3).
4. **Given** the run, **When** the report prints, **Then** it states bass onsets on a kick before and after (for example
   `on kick: 1/3 -> 2/3`), notes moved, and notes kept.

### User Story 2 - The lock never breaks the bass line (Priority: P1)

**Acceptance Scenarios**:

1. **Given** two bass notes inside the window of the same kick, **When** locked, **Then** only the nearer one moves; the
   other stays where it was.
2. **Given** a bass note whose move would start it before the previous bass note's start or after the next bass note's
   start, **When** locked, **Then** it does not move (the order of bass onsets never changes).
3. **Given** a bass note moved earlier, **When** locked, **Then** its end stays where it was (it gets longer); moved
   later, its length shrinks so its end stays where it was, never below one tick; a note whose end would fall at or
   before its new start keeps its length instead.

### User Story 3 - Charts (Priority: P2)

Music works on MG charts. A chart is read with its dialect, locked and written back as a chart through the whole-song
importer (MG-3714), or written as MIDI.

**Acceptance Scenarios**:

1. **Given** a planted funk chart with a KICK lane and a BASS lane, **When** locked with `--dialect funk` and an
   `.mgchart` output, **Then** the output chart imports without refusal and its BASS lane has the same note count, with
   the in-window onsets on the kick.

### Edge Cases

- No kick note on the named drum track (pitches 35 and 36 by default): refused with a message naming the track and the
  option to choose kick pitches; nothing is written.
- The bass track or drum track is missing or ambiguous: refused, nothing written.
- The output names the input file: refused.
- Window 0 or above one beat: refused (a window of one beat or more would move notes between beats).
- A bass note whose onset tick equals a kick onset tick is "on a kick" and never moves; "on kick" counts use the same
  exact tick equality.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A command MUST lock the named bass track to the kick notes of the named drum track within a window given
  in ticks (default: a 32nd note at the song's PPQ), on a MIDI file, a project or (with a dialect) a chart.
- **FR-002**: For each kick, the bass note whose onset is nearest to it within the window (and not already on a kick)
  MUST move its onset onto the kick; ties go to the earlier note.
- **FR-003**: The lock MUST never add, delete, re-pitch or re-velocity a note, never change any track but the bass
  track, and never change the order of bass onsets.
- **FR-004**: A moved note MUST keep its end (minimum length one tick); if that is impossible it keeps its length.
- **FR-005**: The command MUST report bass onsets on a kick before and after, notes moved and the bass note count, as
  text and (with `--json`) as one JSON object.
- **FR-006**: Kick pitches MUST default to 35 and 36 and be selectable (`--kick-pitches`), so drum maps that put the
  kick elsewhere work.
- **FR-007**: Refusals MUST write nothing and exit with the CLI's codes: 2 usage (missing option, output equals input,
  unknown output extension, chart output without a dialect), 3 I/O, 4 unreadable song, 5 refused (track missing or
  ambiguous, no kick notes, window out of range, importer refusal).
- **FR-008**: A chart output MUST go through the whole-song importer and its round-trip self-check; an importer refusal
  is reported and nothing is written.

### Key Entities

- **Lock result**: bass notes before and after, onsets on a kick before and after, moved notes (index, old and new
  start).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted groove, 100% of in-window bass onsets that have a free kick end on a kick.
- **SC-002**: Bass note count before = after in 100% of planted cases.
- **SC-003**: 100% of notes outside the window and of other tracks are unchanged.
- **SC-004**: A rerun on the same input gives byte-identical output.

## Assumptions

- "Chart edit" is met by accepting a chart in and writing a chart out through the MG-3714 importer; the chart's
  written patterns become the importer's literal notes (the importer's documented form).
- No amount or percentage control: every in-window onset moves (a window of 0 would be "off"). A share control can be a
  later id.
- `generate --kick-bass` is unchanged.
