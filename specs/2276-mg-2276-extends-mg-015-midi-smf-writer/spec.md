# Feature Specification: MG-2276 SMF writer length report and untouched event streams

**Feature Branch**: `feat/r7-g091-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2276 (extends passed MG-015 MIDI SMF writer; rule-8 addition, source R8-003). AC-1 show arranged length and sounded span @ export_report.json (test backlog.r8_003.ac01). AC-2 check that a mutation leaves the other event streams unchanged @ revision-diff (test backlog.r8_003.ac02)."

## Clarifications

### Session 2026-12-22

- Q: Which written MIDI file gives the end-of-track tick and the sounded span? → A: full_composition.mid, the bundle's whole-song file (the per-track files carry the same notes).
- Q: Which export routes get the length report in this feature? → A: the export bundle and `midigenesis export --length-report` only; other routes keep their output and can opt in later under their own ids.
- Q: Are streams compared by their bytes or by their events? → A: by their events (absolute tick, status, meta type and data, in file order); two streams with the same events are equal.
- Q: How are bars counted in the length block? → A: 1-based, with the song's own meter map; the arranged end tick is the start tick of the bar after the last arranged bar.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the arranged length beside what actually sounds (Priority: P1)

A musician exports a song and opens the export report. Besides the list of differences, the report now says how long
the song is arranged to be (its bars) and where sound actually starts and stops in the written MIDI file, and where the
file's tracks end. A song whose last section is silent, or whose first notes come late, is visible at a glance: the
silent lead and the silent tail are given in ticks.

**Why this priority**: AC-1 of the ledger; a DAW that trims or extends the file cannot hide a length mismatch any more.

**Independent Test**: Export a planted song (8 arranged bars, notes in bars 2 to 6 only) with the length report on and
read the "length" block of export_report.json.

**Acceptance Scenarios**:

1. **Given** a planted song of 8 arranged bars in 4/4 at 480 ticks per quarter whose notes sound from bar 2 to the end
   of bar 6, **When** it is exported with the length report on, **Then** export_report.json has a "length" block with
   arranged bars 8, arranged end tick 15360, sounded start tick 1920 (bar 2), sounded end tick 11520 (last bar 6),
   end-of-track tick 15360, silent lead 1920 and silent tail 3840.
2. **Given** the same song, **When** it is exported without the length report, **Then** export_report.json has no
   "length" block and every file of the bundle has the same bytes as before this feature.
3. **Given** a song with no notes, **When** it is exported with the length report on, **Then** the sounded span is
   null (not invented) and the silent lead and tail are null.
4. **Given** MG-015 behaviour only (planted: no length block written), **When** the test reads the report, **Then**
   it fails because the block is missing.

---

### User Story 2 - An edit of one track leaves the other event streams alone (Priority: P2)

A musician (or an agent) edits one track and exports again. A check compares the MIDI file of the old revision with
the one of the new revision, stream by stream (the conductor track and each instrument track), and lists which
streams changed. A stream that changed although the edit did not touch it is reported, by track number and name.

**Why this priority**: AC-2 of the ledger; proves that the writer does not disturb other tracks when one changes.

**Independent Test**: Write a planted three-track song, move one note of track 2, write again, compare.

**Acceptance Scenarios**:

1. **Given** two revisions that differ by one note of track 2, **When** their SMF files are compared, **Then** only
   the stream of track 2 is listed as changed and the check of untouched streams passes.
2. **Given** a planted writer fault that also changes the conductor stream (for example a different tempo), **When**
   the same check runs with only track 2 named as touched, **Then** it reports the conductor stream as changed though
   untouched and fails.
3. **Given** two identical revisions, **When** compared, **Then** no stream is listed.
4. **Given** revisions whose track counts differ, **When** compared, **Then** every added or removed stream is listed
   as changed (added or removed), never silently ignored.

### Edge Cases

- A song with no sections: the arranged length falls back to the bar that holds the end of the last note (as the
  song's own bar count does), and the report says the arranged length came from the notes.
- A last note that ends inside a bar: the sounded end bar is the bar that contains its last tick.
- A song whose notes run past the arranged end: the silent tail is 0 and the overrun is given in ticks.
- Tempo or meter changes: bars are counted with the song's own meter map; ticks are absolute.
- Streams are compared by position (track number) with the name shown; renaming a track counts as a change of
  that stream.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export bundle MUST accept an opt-in length report option (off by default). With it off, every file
  of the bundle MUST keep its bytes (no "length" block, MIDI bytes unchanged).
- **FR-002**: With it on, export_report.json MUST carry a "length" block after the existing blocks with: arranged
  bars, arranged end tick, the source of the arranged length ("sections" or "notes"), sounded start tick and 1-based
  bar, sounded end tick and 1-based last bar, the end-of-track tick of the written full MIDI file (full_composition.mid), silent lead ticks,
  silent tail ticks and overrun ticks. Values that do not exist (no notes) MUST be null. The block holds no paths and no time stamps, so the same song gives the same bytes.
- **FR-003**: The command `midigenesis export` MUST take `--length-report`, which turns the option on and prints one
  line `export_length: arranged_bars=<n> sounded_bars=<a>-<b> silent_lead_ticks=<x> silent_tail_ticks=<y>
  end_of_track_tick=<t>` ("none" for missing values). `--length-report` together with `--out` (the MIDI-only export) MUST be refused with exit 2, like the other bundle options.
- **FR-004**: A Qt-free comparison of two SMF files (by their events: absolute tick, status, meta type and data, in file order) MUST list every event stream (track number, track name, "changed",
  "added" or "removed") whose events differ; identical streams are not listed.
- **FR-005**: A check MUST take the comparison and the set of touched track numbers and report every listed stream
  that is not touched; it passes only when that list is empty.
- **FR-006**: The test backlog.r8_003.ac01 MUST prove FR-001 to FR-002 on planted songs, including the planted failure
  (block missing); backlog.r8_003.ac02 MUST prove FR-004 to FR-005 with a planted untouched-stream change.
- **FR-007**: No provider call, no network, synthetic and planted fixtures only; the core stays Qt-free.

### Key Entities

- **Length report**: arranged length, sounded span, end-of-track tick, silent lead, silent tail, overrun.
- **Stream change**: track number, track name, kind of change (changed, added, removed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song, all nine values of the length block equal the expected values exactly.
- **SC-002**: 100% of bundle files written without the option are byte-identical to the files written before this
  feature (the existing export goldens, for example tests/fixtures/r6_export/planted.export_report.json and the MG-015 SMF goldens, are unchanged).
- **SC-003**: The planted one-track edit lists exactly 1 changed stream; the planted untouched-stream fault is caught
  in 1 of 1 runs.

## Assumptions

- "Arranged length" is the song's own bar count (sections first, else the bar of the last note end).
- "Revision-diff" is the comparison of the MIDI files written from two revisions of the song; the workspace's own
  revision history is not changed by this feature.
- The end-of-track tick is read from the written full MIDI file (the latest end mark of its tracks).
