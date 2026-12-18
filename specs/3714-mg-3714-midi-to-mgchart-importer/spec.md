# Feature Specification: Whole-song MIDI to MGChart importer

**Feature Branch**: `feat/mg-3714-midi-to-mgchart-importer`
**Created**: 2026-12-18
**Status**: Draft
**Input**: ledger MG-3714 (owner decision 2026-12-18, lead session: "yes, one chart always latest, and build the importer
first"; predecessor MG-3712; needed by MG-3713 before the translation fidelity run of record). Acceptance follows
research's frozen fidelity rules v1 (`research-fidelity.md`, sha256
ef73b4f74b57ed93f3b4579e46250dc71f87b94b906f548559fddfc8caa5e288, kept in MidiGenesis-tmp, sections 2, 3 and 5).

## Background

Today a chart can only be written by hand (or by Claude) and turned into MIDI (`midigenesis midi-export FILE.mgchart
--dialect D --out F.mid`). `chart-write --notes-from-midi` fills one lane of an existing chart. There is no way to turn a
whole MIDI song into one chart, so the translation fidelity test set (MG-3713, set B: MIDI -> chart -> MIDI) cannot run.

The chart's MIDI export has fixed properties the importer must respect: 480 ticks per quarter note; one track per lane
of the dialect (27 funk lanes, 26 industrial lanes), each on a fixed channel; no program changes; tempo set by the
header and by section TEMPO lines at bar starts (microseconds per quarter = whole part of 60,000,000 / BPM, BPM 20..400);
time signatures written when the bar's metre changes (denominators 2, 4, 8, 16); literal notes through section `TAKE`
lines (start, duration, pitch, velocity in ticks from the section start, no same-pitch overlap inside one lane, at most
200 bars per section and 4096 notes per TAKE line).

## Clarifications

### Session 2026-12-18 (autonomous defaults, recorded as reversible lead decisions)

- Q: How can a part's program and channel survive when the format has neither? → A: CHART 3 gains one song-level line,
  `LANE <code> channel=<1..16> [program=<0..127>]`, allowed only before the first PAT or SECTION. It sets the lane's MIDI
  channel and, with `program=`, writes one program change at tick 0 of the lane's track. A chart without LANE lines
  exports exactly the bytes it did before; older readers refuse the line (it was never valid before).
- Q: What is a part? → A: the notes of one MIDI channel across all tracks: channel, drum flag (channel 10) and the
  program in effect at the channel's first note (none when no program change comes before it). Program changes after
  the first note are reported, not carried (fidelity rules section 2, performance data).
  The program in effect is the last program change on that channel at a tick at or before the first note's tick,
  events ordered by tick, then track, then file order.
- Q: What about note-off (release) velocity? → A: not part of the fidelity rules and not kept; a release velocity
  other than 0 or 64 is counted as `chart.import.release_velocity_dropped`.
- Q: How are overlapping same-pitch notes of one part kept? → A: notes are paired note-on to note-off first in, first
  out per track, channel and pitch (the pairing of the repository's note event reader). A part's notes are spread over
  several lanes on the same channel so that no lane holds two overlapping notes of one pitch; re-reading each lane
  track gives the same notes.
- Q: Refuse or report? → A: required content (notes, parts, tempo map, time signatures) that cannot be held exactly is
  a refusal with one stable reason code and nothing is written. Optional content (fidelity rules: controllers, pitch
  bend, aftertouch, later program changes, system exclusive, text, lyrics, markers, track names, key signatures that do
  not map, other meta events) is left out of the chart and reported per code with a count.
- Q: Which dialect? → A: funk by default (27 lanes), industrial on request. The chart is CHART 3 in both.
- Q: Charts larger than the 256 KiB chart reading limit of `midi-export`? → A: the importer writes them; `midi-export`
  reads charts up to 16 MiB so imported songs can be exported. The importer's own size limit is 16 MiB of chart text.
- Q: Source tempo or time signature missing at tick 0? → A: the export always writes a tempo and a time signature at
  tick 0; the importer uses 120 BPM and 4/4 (the MIDI defaults) and reports `chart.import.default_tempo` or
  `chart.import.default_metre`.
- Q: Which exit codes does the CLI use? → A: 0 written; 2 usage; 3 input file unreadable; 4 refusal (a
  `chart.import.*` code on standard error as `<code>: <message>`, report still printed); 6 output write failure. (Lead
  default, matches the other chart commands.)
- Q: Is there a speed target? → A: a planted 10,000-note song imports (with its self-check) in under 5 seconds on the
  primary platform; no other performance requirement.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Import a whole MIDI song as one chart (Priority: P1)

A researcher or the fidelity runner gives `midigenesis chart-import SONG.mid --out SONG.mgchart`. The chart holds every
note, every part (channel, program, drum flag), the tempo map and the time signatures. Exporting it with `midi-export`
gives the same notes per part at the source resolution.

**Why this priority**: MG-3713 set B cannot run without it.

**Independent Test**: planted fixtures (format 0 and 1, PPQ 96, 480 and 960, tempo and metre changes, drums, overlapping
same-pitch notes, 16 programs) are imported, exported and compared part by part.

**Acceptance Scenarios**:

1. **Given** a planted format 1 file at PPQ 96 with tempo and metre changes, drums and five programs, **When** it is
   imported and the chart exported, **Then** every part's (pitch, onset, duration, velocity) multiset, rescaled to PPQ
   96, equals the source's, and the tempo map and time signatures are identical.
2. **Given** a format 0 file at PPQ 960 with all ticks even, **When** imported and exported, **Then** the same holds.
3. **Given** a part with two overlapping notes of one pitch, **When** imported and exported, **Then** both notes come
   back with their own onsets and durations.
4. **Given** the same file imported twice, **Then** the chart bytes and the report bytes are identical.

### User Story 2 - Refuse what the chart cannot hold, with a reason (Priority: P1)

**Why this priority**: the fidelity rules count refusals by reason; a silent loss would corrupt the rate.

**Independent Test**: one planted file per refusal code gives that code, a nonzero exit and no output file.

**Acceptance Scenarios**:

1. **Given** a file at PPQ 384 with a note at tick 1, **When** imported, **Then** it is refused with
   `chart.import.off_grid` and nothing is written.
2. **Given** a tempo change in the middle of a bar, **Then** `chart.import.tempo_off_bar`.
3. **Given** any refusal, **Then** the report names the code, a message and the first place (track, tick) concerned.

### User Story 3 - Report optional content left out (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a file with controllers, pitch bend, a lyric and a program change after the first note, **When** imported,
   **Then** the chart is written and the report lists `chart.import.controllers_dropped`,
   `chart.import.pitch_bend_dropped`, `chart.import.text_dropped` and `chart.import.program_change_dropped` with counts.

### User Story 4 - Use it from an MCP client (Priority: P3)

**Acceptance Scenarios**:

1. **Given** base64 MIDI bytes, **When** the MCP tool `chart.import_midi` is called, **Then** it returns the same chart
   text and report as the CLI for the same bytes, and the same refusal code on a refused file.

### Edge Cases

- A file with no notes: refused, `chart.import.no_notes`.
- SMPTE division, SMF format 2, unreadable or truncated file: refused, `chart.import.parse_failed`.
- A note-on that is never ended: it ends at its track's last tick (as the note event reader does); reported as
  `chart.import.unterminated_note`; a resulting zero-length note is refused (`chart.import.zero_length_note`).
- A zero-length note (on and off at one tick): refused, `chart.import.zero_length_note`.
- Tempo outside 20..400 BPM, or a microseconds value no written BPM reproduces: `chart.import.tempo_unrepresentable`.
- Time signature off a bar line: `chart.import.metre_off_bar`; denominator other than 2, 4, 8, 16 or numerator
  outside 1..255: `chart.import.metre_unrepresentable`.
- Two tempo or two time-signature events at one tick: the last one counts; the earlier is reported
  (`chart.import.duplicate_meta`). A time signature equal to the one in force is reported
  (`chart.import.redundant_metre`), because the export writes metre events only at changes.
- Time-signature clocks or 32nd-note values other than 24 and 8: reported (`chart.import.metre_clocks`).
- More parts and overlap lanes than the dialect has lanes: `chart.import.too_many_lanes`.
- A note sounding across every bar line of a 200-bar stretch (no possible section cut): `chart.import.no_section_cut`.
- Chart text over 16 MiB: `chart.import.too_large`.
- The importer's own check of the round trip disagrees: `chart.import.roundtrip_mismatch` (a bug guard; nothing
  written).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The importer MUST read format 0 and format 1 files at any PPQ through the repository's SMF reader and
  turn the whole song into one CHART 3 chart of the chosen dialect.
- **FR-002**: Each part (channel, drum flag, program at first note) MUST map to one or more lanes declared with LANE
  lines on that channel and program; lanes are taken in dialect order, drum parts first on the drum lanes.
- **FR-003**: Every note MUST be written as a TAKE note at 480 PPQ; a source time t maps to t * 480 / PPQ and the
  file is refused with `chart.import.off_grid` if any onset, duration, tempo or time-signature tick does not map to a
  whole tick.
- **FR-004**: Sections MUST be cut only at bar lines no note crosses, each at most 200 bars and at most 4096 notes per
  lane; tempo changes go on section TEMPO lines and metre changes on section METRE lines at their bar.
- **FR-005**: The tempo map and time signatures MUST be reproduced exactly (same ticks, microseconds per quarter,
  numerator and denominator); otherwise the file is refused with a code from the Edge Cases.
- **FR-006**: Optional content MUST be counted and reported per code (the full code list is in contracts/cli.md);
  nothing is dropped without a report entry. A key
  signature at tick 0 that the chart's KEY line reproduces byte for byte is carried; any other key signature is
  reported as `chart.import.key_dropped`.
- **FR-007**: Before returning a chart, the importer MUST compile it, re-read the exported MIDI and compare parts,
  tempo map and time signatures with the source at source PPQ; any difference refuses with
  `chart.import.roundtrip_mismatch`.
- **FR-008**: The CHART 3 `LANE` line MUST be read only before the first PAT or SECTION; channel 1..16, program
  0..127, a known lane, at most one LANE line per lane; otherwise a read error. With `program=`, the lane's track gets
  one program change at tick 0 right after its name; the lane's channel replaces the dialect's channel for its notes
  and events. Charts without LANE lines export unchanged bytes.
- **FR-009**: CLI `midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect funk|industrial] [--report
  REPORT.json]` writes the chart atomically and prints the report (JSON, `mg.chart.import/1`) to standard output; a
  refusal exits nonzero, prints the code and writes no file. `--out` may not name the input.
- **FR-010**: MCP tool `chart.import_midi` takes `midi_base64` and optional `dialect`, and returns `chart` and `report`
  (or the refusal code), with the same bytes as the CLI.
- **FR-011**: Output MUST be deterministic: the same input bytes and options give byte-identical chart and report.
- **FR-012**: The importer MUST stay in the Qt-free core with no file, network or provider access; the CLI does the
  file reading and writing.
- **FR-013**: `midi-export` MUST read chart files up to 16 MiB (previously 256 KiB).
- **FR-014**: The chart format reference (docs/mgl/chart.md) MUST document `header.lane` and the CLI reference the new
  command; the CLI-MCP parity table MUST list the pair.

### Key Entities

- **Part**: channel, drum flag, program at first note, its notes (pitch, onset, duration, velocity at source PPQ).
- **Import report** (`mg.chart.import/1`): source sha256, format, PPQ, dialect, parts (channel, program, drum, notes,
  lanes), losses (code, count, first track and tick), refusal (code, message, track, tick) or the chart sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted round-trip fixtures (format 0 and 1; PPQ 96, 480 and 960; tempo and metre changes;
  drums; overlapping same-pitch notes; 16 programs) come back lossless under fidelity rules section 2.
- **SC-002**: Every refusal code has one planted fixture that gives exactly that code and writes nothing.
- **SC-003**: Two runs over every fixture give byte-identical charts and reports.
- **SC-004**: All existing chart export tests and fixture hashes are unchanged (no chart without LANE lines changes).
- **SC-005**: The CLI and the MCP tool give identical charts, reports and refusal codes on the fixtures.
- **SC-006**: A planted 10,000-note song imports, self-check included, in under 5 seconds.

## Assumptions

- Fixtures are built in the test from code; no dataset file (Lakh, GigaMIDI, funk songs) is read or committed.
- The fidelity comparator of MG-3713 uses the same first in, first out pairing; MG-3713 owns the comparison of record.
- Track names, track order, markers and text are not required (fidelity rules section 2) and are reported.
- Section markers the export writes ("Part 1", ...) are not losses (text is not required).
