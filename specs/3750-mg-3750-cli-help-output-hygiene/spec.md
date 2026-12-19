# Feature Specification: Consistent --help, quiet stderr, short stdout lines (MG-3750)

**Feature Branch**: `feat/mg-3748-3752-cli-chart-ux`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-3750: consistent --help, quiet stderr, no huge one-line stdout. AC-1 --help of each listed command matches the documented layout. AC-2 a planted successful run writes nothing to stderr. AC-3 no listed command writes a stdout line over the limit on the planted inputs." Source: Music suggestion MS-21, CLI test-drive findings F#12, F#13, F#16.

## Clarifications

### Session 2026-12-19

- Q: Where does a command's usage go when it is called wrongly? → A: stderr, exit 2, stdout empty (stdout stays for results only).
- Q: What is the stdout line limit? → A: 4096 bytes, except the chart text when it is printed without `--out` (FR-006).
- Q: Does stdout keep `source` when `--out` wrote the file? → A: No; `source` is left out and `out` names the file; `source_sha256` still identifies the bytes.
- Q: Does `midigenesis` with no arguments change? → A: No; it still prints the general usage on stdout and exits 2 (scripts and the MCP parity check read it).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask one command for its own help (Priority: P1)

`midigenesis --help` exits 2 today, and `chart-morph` with no arguments prints the whole 70-line usage. After this feature, `midigenesis --help` prints the usage on stdout and exits 0, and `midigenesis CMD --help` prints only that command's usage lines in a fixed layout and exits 0. A wrong call prints that command's usage on stderr and exits 2.

**Why this priority**: The writer needs the exact form of one command, not the whole manual.

**Independent Test**: For each listed command, `CMD --help` exits 0, its first line is `usage:`, every following usage line starts with `  midigenesis CMD`, and the last line is the exit-code line.

**Acceptance Scenarios**:

1. **Given** any listed command, **When** `midigenesis CMD --help` runs, **Then** stdout has the layout of FR-002, stderr is empty and the exit code is 0 (AC-1).
2. **Given** no arguments to `chart-morph`, **When** it runs, **Then** stderr holds only the `chart-morph` usage, stdout is empty and the exit code is 2.
3. **Given** `midigenesis --help`, **When** it runs, **Then** the full usage is on stdout and the exit code is 0.

### User Story 2 - Successful chart edits are quiet on stderr (Priority: P2)

Batch tools treat anything on stderr as a warning. A successful `chart-extract`, `chart-write`, `chart-morph`, `chart-replace` or `occurrences list` on clean planted inputs writes nothing to stderr.

**Independent Test**: Run each command successfully on the planted chart and check stderr is empty (AC-2).

**Acceptance Scenarios**:

1. **Given** the planted funk chart, **When** the extract, write, morph, replace and list runs of the test succeed, **Then** stderr is empty for each.

### User Story 3 - No huge single lines on stdout (Priority: P2)

`chart-morph --catalog` prints 126 KB on one line, and the edit commands print the whole new chart again on stdout even when `--out` wrote it. After this feature, the JSON these commands print is indented (one field or array item per line), and with `--out` the chart text is left out of stdout (the file holds it) and an `out` field names the file.

**Independent Test**: Run the listed commands on the planted inputs and measure the longest stdout line (AC-3).

**Acceptance Scenarios**:

1. **Given** the planted inputs, **When** `chart-morph --catalog`, `chart-extract`, and `chart-write`/`chart-morph`/`chart-replace` with `--out` run, **Then** no stdout line is longer than 4096 bytes.
2. **Given** `--out`, **When** an edit command succeeds, **Then** stdout has no `source` field, has `out` with the path, and its `source_sha256` equals the SHA-256 of the written file.
3. **Given** no `--out`, **When** an edit command succeeds, **Then** stdout still carries `source` (it is the only copy of the result).

### Edge Cases

- A command with sub-commands (`chart`, `occurrences`) shows all its usage lines on `--help`.
- `--help` together with other options still prints help and exits 0 without running the command.
- Warnings that describe a problem (for example `chart.control.outside` on export) are diagnostics and stay on stderr; they are outside AC-2's clean inputs.
- Scripts that parse the JSON keep working: field names and values are unchanged except `source` with `--out`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Listed commands: `chart-extract`, `chart-write`, `chart-morph`, `chart-replace`, `chart`, `occurrences`, `midi-export`, `analyze`.
- **FR-002**: `midigenesis CMD --help` MUST print to stdout, exit 0: a first line `usage:`, then every usage line of CMD from the general usage (lines starting `  midigenesis CMD `, each followed by its continuation lines, which are the lines directly after it that start with six spaces), then the exit-code line of MG-3749. This holds for every command of the general usage; the listed commands are the ones tested.
- **FR-003**: `midigenesis --help` (and `-h`) MUST print the general usage to stdout and exit 0.
- **FR-004**: A listed command called with wrong or missing arguments that has no more specific message MUST print `error: wrong or missing arguments for CMD` and its FR-002 usage block to stderr and exit 2; stdout stays empty.
- **FR-005**: Successful runs of `chart-extract`, `chart-write`, `chart-morph`, `chart-replace` and `occurrences list` on clean inputs MUST write nothing to stderr.
- **FR-006**: The JSON results of `chart-extract`, `chart-write`, `chart-morph` (including `--catalog`) and `chart-replace` MUST be printed indented, so no line is longer than 4096 bytes on the planted inputs, except the chart text when it is printed (no `--out`).
- **FR-007**: With `--out`, `chart-write`, `chart-morph` and `chart-replace` MUST omit `source` from stdout and add `out` (the path written); every other field is unchanged.

### Key Entities

- **Usage block**: `usage:` line, the command's usage lines, the exit-code line.
- **Line limit**: 4096 bytes per stdout line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 listed commands print a usage block of the FR-002 layout with exit 0 on `--help` (AC-1).
- **SC-002**: 5 of 5 planted successful runs leave stderr empty (AC-2).
- **SC-003**: The longest stdout line over the planted runs of FR-006/FR-007 is at most 4096 bytes (AC-3).
- **SC-004**: `chart-morph --catalog` output goes from one line of about 126 KB to lines of at most 4096 bytes.

## Assumptions

- Out of scope (follow-ups): the `generate` trim lines (F#13), the `analyze` tuning remark, track-count wording, `score-check` loss lines and the occurrence sidecar file size; they are not chart command output.
- Commands with their own usage (memory, factory, lanes, lifecycle) keep it.
- Planted inputs only: `tests/fixtures/chart/funk-002.mgchart` and its export.
- The MCP chart tools are unchanged (they return structured results, not text lines).
