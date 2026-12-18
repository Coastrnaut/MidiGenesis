# Feature Specification: All-metrics batch table (`studio metrics batch`)

**Feature Branch**: `feat/mg-3703-metrics-batch` (spec folder `specs/3703-mg-3703-studio-metrics-batch`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3703 (quality-metrics dialogue, owner request 2026-12-18 ~10:45 EST, lead session). `studio metrics batch
--list LIST --all [--lead-lane-from MAP] --out table.tsv`: score many MIDI files (about 6,000 operator variants) with
every registered metric in one run; one row per file, one column per registered metric (unknown = empty), a
precondition-status column per metric, the file sha256 and the scorer sha; deterministic byte-identical rerun; per-file
values equal `analyze --all` exactly; no process start per file (time 100 files); no metric value changes (reporting
only); logic in the Qt-free core. Predecessor MG-3527.

## Context

Research's quality-metrics screen (C:/GIT/MidiGenesis-tmp/steer-dialogue/quality-metrics/research.md section 2) must
score the 200 O songs and their C1-C10 edit variants (about 200 x 10 x 3 = 6,000 MIDI files) with every registered
metric before the owner's picks are opened. Today the only route is one `midigenesis analyze FILE --all` process per file
(about 0.85 s each on the lead machine, so about 85 minutes for 6,000 files plus a hand-written loop that turns 6,000 JSON
documents into one table). This feature adds one command that writes that table directly. It reports values only: no
metric's computation, value, unknown rule or registry entry changes.

## Clarifications

### Session 2026-12-18

- Q: Does "equal analyze --all" include the melody-track rule, where `analyze --all --melody-track NAME` keeps the
  registry-wide values and replaces only the baseline Melody-category metrics with the isolated line's values? → A: Yes;
  a mapped row reproduces exactly that rule (FR-008), so the cells equal `analyze --all --melody-track NAME` metric by
  metric, including the metrics the rule leaves on the full score.
- Q: What does the command exit with when every listed file fails? → A: 0 with the table written (all rows `error: ...`)
  and `failed` equal to `rows` in the summary; a failed file is data for the screen, not a command failure (FR-012).
- Q: Should the scorer sha change when only the build's source commit changes, even if no metric code changed? → A:
  Yes; the digest names the commit (FR-007), because the table must pin the exact scorer build and "no metric code
  changed" cannot be proven from the binary alone.
- Q: How does the lead map name a lead track whose name is empty or shared with another track (3,464 of 13,733 Lakh
  files, lead 2026-12-18)? → A: a map value `#N` (N a whole number of up to 6 digits) selects the track at index N of the
  song's track list as it opens (format 0 files split per channel; the index MG-3704 lakh-select writes as `lead_track`).
  The row is scored with the --melody-track rule on that track, so it equals `analyze --all --melody-track NAME` whenever
  the track has a unique name; an index past the last track or naming an empty, drums or percussion track gives
  `error: melody-track`. The `lead_track` cell holds `#N` as written. Any other value is a track name (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One table for a list of MIDI files (Priority: P1)

A researcher has a list file naming many MIDI files. They run `studio metrics batch --list files.tsv --all --out
table.tsv` and get one tab-separated table: one row per listed file, in list order, with the file as listed, its sha256,
the scorer sha, and one column per registered metric holding the same value `midigenesis analyze FILE --all` reports,
empty where the metric is unknown.

**Why this priority**: it is the whole tooling ask; without it, the edit-robustness screen is a 6,000-call loop.

**Independent Test**: on a fixture list of committed MIDI files, the table has one data row per file and, for every
file and every metric, the cell equals the `value` of `analyze FILE --all` for that metric (empty when `unknown` is
true).

**Acceptance Scenarios**:

1. **Given** a list naming three fixture MIDI files, **When** the command runs, **Then** the table has a header row and
   three data rows in list order, and every metric cell equals the matching `analyze --all` value written with the same
   number text, or is empty when that metric is unknown.
2. **Given** the same list, **When** the command runs twice into two output files, **Then** the two files are
   byte-identical.
3. **Given** a list whose entries are written relative to the list file's folder, **When** the command runs from another
   working folder, **Then** the files are found and the `file` column shows each entry exactly as written in the list.

---

### User Story 2 - Every empty cell is explained (Priority: P1)

For each metric the table has a status column. A researcher filtering metrics that are unknown on more than 10% of
songs (research screen step 1) reads why a value is missing: `known`, or the metric's own unknown reason (for example
`unknown: no chord map`, `unknown: fewer than two phrases`).

**Why this priority**: research's first screen step drops metrics by precondition failure; it must see the reason, not
only an empty cell.

**Independent Test**: for every row and metric, the value cell is empty exactly when the status cell is not `known`,
and a non-`known` status equals the `explanation` `analyze --all` gives for that unknown metric.

**Acceptance Scenarios**:

1. **Given** a fixture without a chord map, **When** the table is written, **Then** each chord-map metric's value cell is
   empty and its status cell holds the metric's unknown explanation.
2. **Given** a listed file that cannot be read or parsed, **When** the table is written, **Then** that file still has
   its row: its `row_status` names the failure, its sha256 is empty if the file could not be read, every metric value is
   empty and every metric status is `not scored`, and the other rows are unaffected.

---

### User Story 3 - Lead lane per file (Priority: P2)

Melody, interval, development and hook metrics depend on which track is the lead. A researcher passes
`--lead-lane-from map.tsv`, mapping listed files to the exact name of their lead track. For a mapped file, the values
equal `analyze FILE --all --melody-track NAME`; for an unmapped file, they equal `analyze FILE --all`.

**Why this priority**: the 200 songs have known lead lanes (parents map); without it, melody metrics use the automatic
lead choice, which research may not want. The table is still useful without it.

**Independent Test**: on a fixture with several pitched tracks, the mapped row's melody metrics equal `analyze --all
--melody-track NAME` and differ from the unmapped row of the same file listed under another name.

**Acceptance Scenarios**:

1. **Given** a map line `a.mid<TAB>LEAD_V`, **When** the command runs, **Then** row `a.mid` has `lead_track` `LEAD_V`
   and its values equal `analyze a.mid --all --melody-track LEAD_V`.
2. **Given** a map line naming a track that does not exist, is ambiguous, is empty or is drums/percussion in that file,
   **When** the command runs, **Then** that row's `row_status` is the same refusal `analyze --melody-track` gives
   (`error: melody-track`), its metric cells are empty and `not scored`, and the run continues.
3. **Given** a map line whose file is not in the list, or a file mapped twice, **When** the command runs, **Then** the
   command is refused before any scoring and no table is written.

---

### User Story 4 - Fast enough for 6,000 files (Priority: P2)

The command scores all files in one process. With `--jobs N` it scores files on N threads; the table is byte-identical
for every N.

**Why this priority**: the screen must finish before the owner's picks; one process per file costs the start-up time on
every file.

**Independent Test**: time the command on 100 MIDI files at `--jobs 1` and `--jobs 4`; record both timings and the
`analyze` per-file loop timing in the feature evidence; the tables of the two runs are byte-identical.

**Acceptance Scenarios**:

1. **Given** 100 listed files, **When** the command runs with `--jobs 1` and with `--jobs 4`, **Then** the two tables are
   byte-identical and both runs start no child process.

### Edge Cases

- Empty list (no entries after blank and comment lines are skipped): refused with a usage error; no table is written.
- Duplicate list entry (same text twice): refused before scoring; the message names the entry.
- Output file exists: refused unless `--overwrite`; nothing is written on refusal.
- `--jobs` that is not a whole number from 1 to 16: refused with a usage error before any file is read.
- `--all` missing: refused with a usage error (the baseline-only table is not offered; `--all` keeps the command line
  the same as `analyze --all`).
- A cell text containing a tab, carriage return or newline (an explanation or a file entry): written with each such
  character replaced by a space so every row keeps the header's column count; list entries that contain a tab are
  impossible because the first tab ends the path field.
- A metric whose value is not finite: written as the value `analyze --all` writes for it (the same number writer), so
  the equality holds; no rounding is added.
- Files other than MIDI that `analyze` accepts (`.mgproj`, MusicXML): accepted the same way, since rows equal `analyze`.
- An interrupted run (killed): no partial table is left under the output name (the table is written to a temporary name
  and renamed when complete).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio CLI MUST offer `studio metrics batch --list LIST --all --out TABLE [--lead-lane-from MAP]
  [--jobs N] [--overwrite]`. It needs no open song.
- **FR-002**: LIST is a UTF-8 text file. Each non-blank line that does not start with `#` is one entry; the entry's path
  is the text before the first tab (the rest of the line is ignored, so a TSV whose first column is the path works). A
  relative path is resolved against the folder of the list file. Trailing carriage returns are removed from each
  line (CRLF lists work). Entries are scored and written in list order. Two entries with different text that resolve
  to the same file are two rows; the same text twice is refused (Edge Cases).
- **FR-003**: The table MUST be tab-separated text with `\n` line ends and one header row. Columns, in order: `file`
  (the entry as written), `sha256` (lowercase hex of the file bytes), `scorer_sha256`, `lead_track`, `row_status`, then
  one column per registered metric in registry order named by the metric id, then one column per registered metric in
  registry order named `status:<metric id>`.
- **FR-004**: A metric value cell MUST hold exactly the number text `midigenesis analyze FILE --all` writes for that
  metric's `value` (same number writer), and MUST be empty when that metric is unknown. The value is taken from the same
  registry-wide evaluation `analyze --all` uses; no metric computation, rounding, normalisation or unknown rule changes.
- **FR-005**: A `status:<id>` cell MUST hold `known` for a known value, the metric's own unknown explanation (as
  `analyze --all` reports it) for an unknown value, and `not scored` when the row failed. Every empty value cell is
  therefore explained.
- **FR-006**: `row_status` MUST be `ok` for a scored file, or `error: <reason>` for a file that could not be read
  (`error: io`), parsed (`error: parse`) or whose mapped lead track was refused (`error: melody-track`), with the
  loader's message after the reason. A failed row never stops the run.
- **FR-007**: `scorer_sha256` MUST be the same in every row of one run: the sha256 of a text naming the table schema
  (`mg.metrics_batch.v1`), the build's source commit and engine version, and every registered metric's id, version,
  family and kind in registry order. Two runs of the same build give the same value; a build with another source commit or
  registry gives another value. The summary names the source commit it was computed from.
- **FR-008**: With `--lead-lane-from MAP`, each MAP line (same comment and blank-line rules as LIST) is `entry<TAB>track
  name`, where `entry` is written exactly as in LIST. A mapped file is scored as `analyze FILE --all --melody-track
  NAME` and its `lead_track` cell holds NAME; a value `#N` applies the same rule to the track at index N (Clarifications); an unmapped file is scored as `analyze FILE --all` and its `lead_track` is
  empty. A MAP entry not in LIST, an entry mapped twice or a line without a track name refuses the whole run before
  scoring.
- **FR-009**: Rerunning with the same build, list, map and files MUST produce a byte-identical table, for any `--jobs`
  value from 1 to 16 (default 1).
- **FR-010**: All files MUST be scored inside the one command process; no process is started per file.
- **FR-011**: The table MUST be written only after every row is computed, to a temporary file in the output folder that
  is renamed to TABLE; an existing TABLE is refused without `--overwrite`.
- **FR-012**: On success the command MUST print a JSON summary (`schema` `mg.metrics_batch.summary.v1`, `rows`,
  `scored`, `failed`, `metric_count`, `scorer_sha256`, `source_commit`, `jobs`, `out`, `interpretation` "diagnostic values, not
  quality judgements"). Exit codes: 0 written (also when some rows failed), 2 usage, 3 list/map/output I/O, 5 list or
  map validation, 7 output exists.
- **FR-013**: The table-building logic (list and map parsing, row building, column layout, scorer digest and TSV text)
  MUST live in the Qt-free core library; the studio command only reads files, calls it and writes the table.
- **FR-014**: The studio catalogue, the generated CLI reference and the parity map MUST list the command, regenerated
  from the built programs.
- **FR-015**: The command is offline: it contacts no provider and opens no network connection.

### Key Entities

- **Batch list**: ordered entries, each a path as written plus its resolved location.
- **Lead map**: entry text to exact track name.
- **Batch row**: entry, file sha256, lead track, row status, and per metric a value (or none) and a status text.
- **Scorer digest**: the sha256 identifying the build and registry that produced the values.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixture file and every registered metric (133 at the time of writing), the table cell equals
  the `analyze --all` value text, or is empty with the matching unknown explanation; 0 mismatches.
- **SC-002**: Two runs, and runs at `--jobs 1` and `--jobs 4`, give byte-identical tables (equal sha256).
- **SC-003**: 100 files are scored in one process; the evidence records the batch time at `--jobs 1` and `--jobs 4`
  against the one-process-per-file `analyze --all` loop on the same 100 files, and the batch at `--jobs 1` is not slower
  than the loop.
- **SC-004**: 100% of empty value cells have a non-`known` status cell; every data row has exactly the header's column
  count.
- **SC-005**: No metric value changes: the existing metric, analyze and registry tests and golden hashes pass unchanged.

## Assumptions

- Entries are song files. Titles (charts) are not resolved by this command; the caller exports a chart to MIDI first
  (`midigenesis midi-export`), as the 6,000 operator variants already are MIDI files. The ledger scope's "or titles" is
  met by listing the exported files.
- The lead map names the exact track name of each file, as `analyze --melody-track` takes it; research converts its
  parents map (lane codes) to track names. This keeps rows equal to `analyze`.
- Value columns come first and status columns after them, so a reader can take the metric block as one slice.
- Song-level descriptors, seam tables, melody-chord fit and the composite are not part of the table: the table holds the
  registered metrics `analyze --all` reports under `metrics`.
- Rows of failed files are kept so the row count always equals the list's entry count.
- MG-3527 (predecessor) is in main; this feature does not depend on its internals.
