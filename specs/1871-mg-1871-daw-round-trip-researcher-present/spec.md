# Feature Specification: Metrics before and after a MIDI file round trip (MG-1871)

**Feature Branch**: `feat/g-docs-mcp` (group branch; spec folder `specs/1871-mg-1871-daw-round-trip-researcher-present`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1871 (DAW round trip, researcher: present; source CAP-0348 / R-IDEA-8081). AC-1: After a
song is exported as a Standard MIDI File and read back, the round-trip report shows a table with each catalogue metric for
the original song and for the re-read song side by side, and marks any metric whose value changed. Test
daw.smf_roundtrip_metrics_table [fail: The table compares the original song with itself, so a value changed by the export
is never shown]."

**Background**: a researcher who moves songs between MidiGenesis and a DAW needs to know which measurements survive the
trip through a Standard MIDI File. Today they must export the song, open the file again and compare two metric lists by
hand. Measured on the example plan `examples/morning_canon.mgl`: 18 of the 133 registered metrics (harmony, cadence and
theme recurrence) become unknown after the round trip, because a plain MIDI file carries no chords. Nothing in the product
shows this today.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Should changed metrics make the command fail (a non-zero exit)? → A: No. The round trip is a diagnostic report;
  the command exits 0 whenever the table was built, whatever `changed_count` is.
- Q: Which song inputs does the option accept? → A: Every input `studio metrics` accepts (MGL plan, project file, MIDI
  file, workspace revision); a MIDI file input makes a second round trip of an already re-read song.
- Q: How are values written in the text table? → A: Numbers with 6 significant digits, `unknown` for a null value, and
  `changed` in the last column of a changed row (empty otherwise); the JSON rows keep full precision.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which metrics a MIDI round trip changes (Priority: P1)

A researcher asks for the metrics of a song with the round-trip option. The answer lists every registered metric with
the value for the song as it is, the value for the song after it was written as a Standard MIDI File and read back, and a
mark on each metric whose value changed, plus how many changed.

**Why this priority**: it is the whole capability: the comparison must use the re-read song, never the original twice.

**Independent Test**: on `examples/morning_canon.mgl`, the round-trip table shows at least one changed metric; every
original value equals the plain metrics of the song, and every re-read value equals the plain metrics of the MIDI file
that `studio export --format mid` writes for the same song, read with `studio metrics --input song.mid`.

**Acceptance Scenarios**:

1. **Given** a song, **When** the researcher runs `studio metrics --input SONG --smf-roundtrip --json`, **Then** the result
   holds a round-trip block with one row per registered metric (metric id, original value, re-read value, changed), the
   number of changed metrics and a plain text table of the same rows.
2. **Given** the example plan, **When** the round trip runs, **Then** at least one metric is marked changed, and for that
   metric the re-read value differs from the original value (for example a harmony metric that becomes unknown).
3. **Given** the same song exported by `studio export --format mid` and opened with `studio metrics --input song.mid`,
   **When** those values are compared with the table's re-read column, **Then** they are equal for every metric.
4. **Given** a metric that is unknown in both songs or has the same value in both, **When** the table is built, **Then**
   it is not marked changed.

### Edge Cases

- A metric known in one song and unknown in the other is marked changed; unknown is shown as null, never as 0.
- `--smf-roundtrip` together with `--seeds` is refused as a usage error (the round trip is of one revision, not of seed
  means), before anything is computed.
- The song itself and the workspace are never changed, and no file is written: the round trip happens in memory.
- A song whose MIDI file cannot be read back (an export the reader refuses) ends with the reader's error and no table.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio metrics` MUST accept the option `--smf-roundtrip`.
- **FR-002**: With the option, the song MUST be written as the same Standard MIDI File bytes `studio export --format mid`
  writes for the same revision with no further options, and read back with the same reader `studio metrics --input FILE.mid` uses.
- **FR-003**: The result MUST carry a round-trip block (schema `mg.studio.smf_roundtrip_metrics/1`) with one row per
  registered metric in registry order: `id`, `original` (number or null), `reread` (number or null), `changed`
  (true when exactly one side is unknown or both are known and differ).
- **FR-004**: The block MUST give `changed_count`, the size and sha256 of the MIDI file bytes, and a plain text table
  (`table`, one line per row after a header line: metric, original, re-read, a `changed` mark).
- **FR-005**: The block MUST state it is diagnostic, not a judgement of quality, like the other metric outputs.
- **FR-006**: Without the option, `studio metrics` output MUST be unchanged.
- **FR-007**: `--smf-roundtrip` with `--seeds` MUST be refused with exit 2 before anything is computed.
- **FR-009**: The command MUST exit 0 when the table is built, whatever the number of changed metrics; the option works
  with every input `studio metrics` accepts.
- **FR-010**: The text table MUST print numbers with 6 significant digits, `unknown` for a null value and `changed` in
  the last column of a changed row.
- **FR-008**: The test `daw.smf_roundtrip_metrics_table` MUST fail when the re-read column equals the original song's
  metrics instead of the re-read file's metrics (the planted failure of AC-1).

### Key Entities

- **Round-trip row**: metric id, original value, re-read value, changed flag.
- **Round-trip block**: schema, interpretation, MIDI file size and sha256, rows, changed count, text table.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the example plan, every registered metric (133 today) appears in the table exactly once, and at least
  1 is marked changed.
- **SC-002**: 100% of re-read values equal the metrics of the exported file read on its own; 100% of original values equal
  the song's own metrics.
- **SC-003**: The planted comparison of the song with itself shows 0 changed metrics and is reported by the test as a
  failure.

## Assumptions

- The default Standard MIDI File of `studio export --format mid` (no song marks) is the file a DAW receives; song marks
  are out of scope here.
- The registered metric catalogue is the set `studio metrics` reports today.
- Exact equality decides "changed": the two values come from the same computation, so no tolerance is needed.
