# Feature Specification: chart-import names lanes by part, not channel order

**Feature Branch**: `feat/mg-3728-import-fidelity`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3728 (owner decision 305; predecessor MG-3714). Music's test-drive of build-proto-f720663c14
(BRIEF-chart-import.md 41c24de5, item 1) and research proposal P8 (proposals-20261219.md), both kept in MidiGenesis-tmp.

## Background

`midigenesis chart-import FILE.mid --out SONG.mgchart [--dialect funk|industrial]` (MG-3714) turns a whole MIDI song
into one CHART 3 chart. Today a part is all notes of one MIDI channel, and parts take the dialect's lanes in a fixed
pool order (drum parts the drum lanes first, the others the other lanes). Funk factory songs put their parts on
channels that vary per song, so the lane a part gets has nothing to do with its instrument. In Music's test-drive the
channel 2 track "17 Trumpet" became lane BASS and the channel 8 track "08 Electric bass" became SYNB. `midi-export` then
wrote the trumpet onto the track named "08 Electric bass"; REAPER routes by track name, so the trumpet played through
the bass instrument, and every lane-aware rule (bass-kick lock, per-instrument range bounds, hook and lead lanes) read
the song wrongly.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Does the report keep its schema name now that parts gain fields? → A: yes, `mg.chart.import/1`; the new part
  fields and the `diagnostics` list are additive, and every existing field keeps its meaning.
- Q: Does the MCP tool `chart.import_midi` follow the same lane rule? → A: yes; it calls the same core importer, so its
  chart and report stay equal to the CLI's (the MG-3714 parity test covers it).
- Q: Should a warning ever stop the import? → A: no; `lane_by_order` and `lane_by_program` are reported only, exit
  code 0. Refusals stay the MG-3714 codes.
- Q: Which dialect does the name rule use? → A: the import's dialect (funk by default, industrial on request); the same
  three steps apply to both, each with its own lane names and program table.
- Q: Which name does the exported bass track carry once MG-3729 lands? → A: MG-3729 keeps a source name that differs
  from the dialect's (LANE name=), so the AC-1 bass track is "08 Electric bass"; the lane choice tested here is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Named tracks land on their own lanes (Priority: P1)

Music imports a factory song whose tracks are named after the dialect's lanes ("17 Trumpet", "08 Electric bass,
finger and slap") and whose channels differ from song to song. Each track's notes land on the lane its name gives.

**Why this priority**: it is the defect that blocks editing and rendering imported songs.

**Independent Test**: a planted file with a trumpet track on channel 2 and a bass track on channel 8 imports in funk
with the trumpet notes on lane TPT and the bass notes on lane BASS.

**Acceptance Scenarios**:

1. **Given** a planted format 1 file with track "17 Trumpet" on channel 2 and track "08 Electric bass" on channel 8,
   **When** it is imported with the funk dialect, **Then** the trumpet notes are on lane TPT and the bass notes on lane
   BASS, and the report gives `track_name` as the lane source of both parts.
2. **Given** several drum tracks named "01 Kick", "02 Snare and ghost notes" and "03 Hi-hat", all on channel 10,
   **When** imported, **Then** each track's notes are on lane KICK, SNARE and HATS.

### User Story 2 - Unnamed tracks follow their GM program (Priority: P2)

A general MIDI file has no lane names but sets programs. Each part lands on the lane that fits its program, with a
diagnostic that says so.

**Independent Test**: a planted file with unnamed tracks, a trumpet program (56) on channel 2 and a bass program (33)
on channel 8, imports to TPT and BASS in funk, with the diagnostic `chart.import.lane_by_program`.

**Acceptance Scenarios**:

1. **Given** unnamed tracks with programs 56 (trumpet) and 33 (finger bass), **When** imported in funk, **Then** the
   parts are on TPT and BASS and the report lists `chart.import.lane_by_program` with a count of 2.
2. **Given** an unnamed drum track on channel 10 whose most frequent pitch is 38 (snare), **When** imported, **Then**
   its notes are on lane SNARE with lane source `drum_pitch`.

### User Story 3 - Neither name nor program: order, with a warning (Priority: P3)

A part with no usable name and no program (or a program whose lanes are taken) gets the next free lane in the
dialect's order, as before, and a warning names it.

**Acceptance Scenarios**:

1. **Given** an unnamed track with no program change, **When** imported, **Then** it gets a lane by order, the report
   lists the warning `chart.import.lane_by_order`, and the CLI prints a line starting
   `warning: chart.import.lane_by_order` on standard error (the import still exits 0).

### User Story 4 - Export puts every lane back on its own track (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the AC-1 file imported in funk, **When** the chart is exported with `midi-export --dialect funk`, **Then**
   the trumpet notes are on the track named "17 Trumpet" and the bass notes on the bass lane's track (named "08 Electric
   bass, finger and slap", or the source's own name "08 Electric bass" once MG-3729 keeps track names), and
   the notes per channel are the source's notes (the importer's self-check still passes).

### Edge Cases

- Two tracks name the same lane: the first (lowest track index) takes it; the second falls to its program, then order.
- One track holds notes on two channels: each (track, channel) is its own part; both read the same track name, the
  first channel takes the named lane and the other falls back.
- A track name that names no lane ("Lead Vox"): program, then order.
- A program whose preferred lanes are all taken: the next fallback (order), with the order warning.
- A part whose same-pitch notes overlap still takes extra lanes of its own part from the pools; the extra lanes are
  listed in the part's report entry and are not counted as order fallbacks.
- Format 0 files (one track): parts are per channel, as before; names do not apply unless the one track's name names a
  lane, in which case the first part takes it.
- A file whose parts need more lanes than the dialect has: refused `chart.import.too_many_lanes`, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A part is the notes of one source track and one channel. Parts are ordered by track index, then channel.
- **FR-002**: A part's track name is the first non-empty track name (FF03) of its source track; a track without one
  gives no name (null in the report), and later names on the same track are ignored.
- **FR-003**: A track name names a lane when, compared case-insensitively after trimming spaces, it equals the lane's
  dialect track name, or it equals the lane's code, or it is the factory form "NN Name" where NN (one or two digits)
  is the lane's number in the dialect's track order (1-based) and the first word of Name equals the first word of the
  lane's track name after its number.
- **FR-004**: Lane choice has three steps: (1) the track name (lane source `track_name`); (2) for a drum part (channel
  10) the drum lane of its most frequent pitch under the dialect's drum map (`drum_pitch`), and for any other part the
  dialect's program table for the program at its first note (`program`); (3) the next free lane in the dialect's pool
  order (`order`).
- **FR-005**: All parts take their step-1 lanes first, then all remaining parts their step-2 lanes, then the rest by
  order, each step in part order, so a fallback never takes a lane that a named track names.
- **FR-006**: A step-2 choice counts the diagnostic `chart.import.lane_by_program`; a step-3 choice counts the warning
  `chart.import.lane_by_order`. Both appear in the report's `diagnostics` list (code, count, first track) and the CLI
  prints each warning as `warning: <code>: <message>` on standard error. Neither changes the exit code.
- **FR-007**: Each report part lists `track` (source track index), `track_name` (or null), `channel`, `program` (or
  null), `drum`, `notes`, `lane_from` and `lanes`.
- **FR-008**: A channel's program is the program in effect on that channel at the channel's first note (as in MG-3714);
  every part on the channel uses it (also for the program table), and every lane of the channel carries it on its LANE
  line, so the exported channel has the same program.
- **FR-009**: Same-pitch overlaps of a part take extra lanes from the pools (drum parts the drum pool first) after all
  primary lanes are chosen.
- **FR-010**: The self-check compares the exported song with the source per channel (program and notes), as before.
- **FR-011**: The program table is fixed per dialect, written in the plan, and covers all 128 GM programs.
- **FR-012**: Two imports of one file give byte-identical charts and reports.

### Key Entities

- **Part**: (source track, channel), its notes, track name, program, drum flag, lane source and lanes.
- **Lane source**: `track_name`, `drum_pitch`, `program` or `order`.
- **Diagnostic**: code, count and the first track it applied to.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted AC-1 file, 100% of trumpet notes are on TPT and 100% of bass notes on BASS (funk).
- **SC-002**: In the planted unnamed file, every part's lane matches its program's table entry and the program
  diagnostic count equals the number of such parts.
- **SC-003**: In the planted file with neither, the order warning is in the report and on standard error.
- **SC-004**: After import and export, each planted part's notes are on the track named after its lane; the importer's
  per-channel self-check passes on every planted fixture of MG-3714's test, which still passes.
- **SC-005**: Reruns are byte-identical.

## Assumptions

- Real-song validation (funk factory songs 001-003: lane roles match source track names) is run later by Music and
  research outside the committed tests; only counts are reported. Committed tests use planted synthetic MIDI only.
- Track names are not yet written back on export (MG-3729 owns the track-name round trip); a named factory track
  already comes back under the same name because its lane's track name is that name.
- The chart format is unchanged by this feature.
- Out of scope: CHART scoring, locked rules, v4_target, sections and titles (MG-3729), the fidelity runner (MG-3720).
