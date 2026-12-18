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
- Q: (lead, 2026-12-18, replacing the first draft's off-grid, mid-bar and default refusals) Real MIDI has odd PPQs,
  ticks off any grid and tempo or metre changes inside bars; should those be refused? → A: no. The format is extended
  additively instead, with two more CHART 3 header lines before the first PAT or SECTION: `PPQ <1..32767>` (the file's
  ticks per quarter; TAKE ticks and bar sizes use it; with a PPQ other than 480 a chart holds only TAKE, METRE and
  CHORDS content) and `MAP ...` (`MAP exact`, `MAP TEMPO tick us`, `MAP METRE tick n/d clocks 32nds`, `MAP KEY tick sf
  mi`): any MAP line makes the MAP events the song's whole tempo, time-signature and key map at exact ticks, and the
  bar metres then write none. Zero-length notes (note-on and note-off at one tick) are kept as TAKE duration 0 in
  CHART 3. A song without tempo or time signature exports without them. Old charts stay byte-identical. Bars follow
  the song's time signatures when every signature falls on a bar line and every bar is a whole number of ticks;
  otherwise they are containers of four quarters (the MAP lines keep the real signatures).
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
   imported and the chart exported, **Then** every part's (pitch, onset, duration, velocity) multiset equals the
   source's at PPQ 96, and the tempo map and time signatures are identical.
2. **Given** a format 0 file at PPQ 383 with odd ticks, a mid-bar tempo change and a mid-bar time signature, **When**
   imported and exported, **Then** the same holds.
3. **Given** a part with two overlapping notes of one pitch, **When** imported and exported, **Then** both notes come
   back with their own onsets and durations.
4. **Given** the same file imported twice, **Then** the chart bytes and the report bytes are identical.

### User Story 2 - Refuse what the chart cannot hold, with a reason (Priority: P1)

**Why this priority**: the fidelity rules count refusals by reason; a silent loss would corrupt the rate.

**Independent Test**: one planted file per refusal code gives that code, a nonzero exit and no output file.

**Acceptance Scenarios**:

1. **Given** a file with 17 channels' worth of overlapping parts needing more lanes than the dialect has, **When**
   imported, **Then** it is refused with `chart.import.too_many_lanes` and nothing is written.
2. **Given** bytes that are not a MIDI file, **Then** `chart.import.parse_failed`.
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
  `chart.import.unterminated_note`. A note-off with no open note: reported as `chart.import.unmatched_note_off`.
- A zero-length note (on and off at one tick): kept (TAKE duration 0).
- Any PPQ, ticks off any grid, tempo and time-signature events at any tick, several at one tick, redundant ones, any
  clocks values: all kept exactly (MAP and PPQ lines). A time signature whose denominator exponent is over 30 is left
  out and reported (`chart.import.meta_dropped`).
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
- **FR-003**: Every note MUST be written as a TAKE note at the source PPQ (chart PPQ line), with its exact onset and
  duration, zero-length notes included.
- **FR-004**: Sections MUST be cut only at bar lines no note crosses, each at most 200 bars and at most 4096 notes per
  lane; bar metres follow the song's time signatures where they fit (see Clarifications), else four-quarter bars.
- **FR-005**: The tempo map, time signatures (all four bytes) and key signatures MUST be reproduced exactly at their
  ticks through MAP lines, in the source's order within a tick.
- **FR-006**: Optional content MUST be counted and reported per code (the full code list is in contracts/cli.md);
  nothing is dropped without a report entry. 
- **FR-007**: Before returning a chart, the importer MUST compile it, re-read the exported MIDI and compare parts,
  tempo map and time signatures with the source at source PPQ; any difference refuses with
  `chart.import.roundtrip_mismatch`.
- **FR-008a**: The CHART 3 `PPQ` and `MAP` lines MUST behave as in the Clarifications and docs/mgl/chart.md, with
  read errors for out-of-range values, a second PPQ line, MAP events out of time order, a denominator that is not a
  power of two, and PAT, LAYER or section lines other than TAKE, METRE and CHORDS under a PPQ other than 480; an event
  after the song's end stops the build.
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
- **FR-014**: The chart format reference (docs/mgl/chart.md) MUST document the LANE, PPQ and MAP lines (a prose
  section, outside the MG-3674 directive catalogue, so the generated fixture sets stay unchanged) and the CLI reference the new
  command; the CLI-MCP parity table MUST list the pair.

### Key Entities

- **Part**: channel, drum flag, program at first note, its notes (pitch, onset, duration, velocity at source PPQ).
- **Import report** (`mg.chart.import/1`): source sha256, format, PPQ, dialect, parts (channel, program, drum, notes,
  lanes), losses (code, count, first track and tick), refusal (code, message, track, tick) or the chart sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted round-trip fixtures (format 0 and 1; PPQ 96, 383, 480 and 960; odd ticks; mid-bar tempo and metre; tempo and metre changes;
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
