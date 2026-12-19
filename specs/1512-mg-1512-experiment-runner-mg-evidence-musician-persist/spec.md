# Feature Specification: An issue report keeps what was heard, how, when and of which revision

**Feature Branch**: `feat/w1-g004-evidence` (ledger id MG-1512)

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-1512 AC-1: An issue report keeps the excerpt range that was heard, the renderer, the time
and the song revision. Test backlog.cap_0170.ac01_issue_report_keeps_excerpt [fail: The report keeps only free text.]"

## Background

A factory song folder (MG-3659) can hold a person's listening note (a `listen` event, MG-3663). It keeps free text and an
optional free-text "where". A later reader cannot tell which seconds of the song the person heard, through which
renderer, when, or which version of the song it was: after a repair or a rebuild the note may describe bytes that no
longer exist.

## Clarifications

### Session 2026-12-18

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Where is the issue report kept? → A: In the song's own record, as a person-authored `listen` event (the existing
  listening-note kind, MG-3663), so one record holds the song's whole history.
- Q: In what unit is the excerpt given? → A: Seconds from the song start (decimal), checked against the MIDI file's length.
- Q: Which revision is named? → A: The last recorded MIDI file of the song and its recorded sha256; a file changed since its
  record is refused rather than guessed.
- Q: Is the renderer required? → A: Yes; without it the report is refused. The runner does not render; the person names it.
- Q: Which time is kept? → A: The time the person listened (`heard_utc`, defaults to now) beside the event's record time.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Report an issue heard in a song (Priority: P1)

A musician listens to a song of a factory batch, hears a problem between two times and reports it with the experiment
runner. The report is kept in the song's record with the heard range, the renderer, the time of listening and the song
revision (the MIDI file and its sha256) as separate fields, next to the free text.

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `backlog.cap_0170.ac01_issue_report_keeps_excerpt`.

**Acceptance Scenarios**:

1. **Given** a planted song folder with a recorded MIDI file, **When** the musician reports an issue heard from 4.5 s to
   9 s with renderer "FluidSynth 2.4 GeneralUser GS" at a given time, **Then** listing the song's issues returns the text,
   the range 4.5-9 s, the renderer, the heard time and the revision (the MIDI path and the sha256 of its current bytes),
   and the song record still checks clean.
2. **Given** the same song, **When** the musician leaves out the range, the renderer or the text, **Then** the report is
   refused and nothing is written.
3. **Given** a range that ends after the song or starts after it ends, **When** the musician reports it, **Then** the
   report is refused and nothing is written.
4. **Given** a song whose MIDI file was changed after its last record entry, **When** the musician reports an issue,
   **Then** the report is refused, because its revision cannot be named.

### Edge Cases

- No MIDI step recorded yet: refused (`evidence.issue.no_revision`).
- Heard time omitted: the time of the report is used and stored as the heard time.
- Free text over 2000 characters: refused (the listen-event limit).
- Several reports on one song: listed in record order.
- A listen event written before this feature (text only): listed with its text and the missing fields named `absent`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence issue-report add --song DIR --author NAME --text TEXT --from SECONDS --to SECONDS --renderer
  NAME [--heard-utc YYYY-MM-DDTHH:MM:SSZ] [--where TEXT]` MUST append one person-authored `listen` event to the song
  record whose data holds `text`, `excerpt` {from_s, to_s}, `renderer`, `heard_utc` and `revision` {path, sha256}.
- **FR-002**: The revision MUST be the song's last recorded MIDI file and its recorded sha256; the bytes on disk MUST equal
  that sha256, else `evidence.issue.revision_changed`; no recorded MIDI, `evidence.issue.no_revision`.
- **FR-003**: The range MUST satisfy 0 <= from < to <= song length in seconds (from the MIDI file's tempo map), else
  `evidence.issue.range`.
- **FR-004**: A missing text, range or renderer MUST be a usage error; nothing is written on any refusal. The text is 1
  to 2000 characters, the renderer 1 to 200 and `where` at most 200; `--heard-utc` is `YYYY-MM-DDTHH:MM:SSZ` (any valid
  time; a malformed one is a usage error).
- **FR-005**: `mg_evidence issue-report list --song DIR` MUST return every listen event of the song in record order with
  its text, excerpt, renderer, heard time, revision, author and record time; a field an older event lacks is `absent`.
- **FR-006**: The song record MUST still pass the factory record check after a report (append through the record API).
- **FR-007**: No network or provider contact; nothing but the song's event log is written. A report holding a
  secret-looking value is refused by the record's secret scan (`evidence.issue.record`) and nothing is written.

### Key Entities

- **Issue report**: a `listen` event with structured data (text, excerpt, renderer, heard_utc, revision).
- **Song revision**: the MIDI file path in the song folder and its sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A report read back gives all four facts (range, renderer, time, revision) exactly as given, 4 of 4.
- **SC-002**: Each of the planted refusals (missing range, missing renderer, range past the end, changed MIDI) leaves the
  event log byte-identical.

## Assumptions

- The renderer is free text naming the synthesiser and sound set (e.g. "FluidSynth 2.4 GeneralUser GS"); the runner
  renders nothing itself.
- "Time" is when the person listened (heard_utc); the event's own record time is kept as well.
- The existing listen-event writer in the studio is unchanged; this is a second, structured writer.
