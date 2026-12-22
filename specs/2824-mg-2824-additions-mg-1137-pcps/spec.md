# Feature Specification: `auto log --run 1` is unchanged by an album run (MG-2824, additions to MG-1137)

**Feature Branch**: `feat/r7-g144-album` (slot 1)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2824, rule-8 addition to the passed MG-1137. AC-1: album orchestration exists; a dedicated
album-run route and a compatibility assertion are not found. AC-2: no explicit byte-for-byte comparison of `auto log --run
1` output before and after."

The words used here: a **song run** is a `studio auto run` (branch `auto/run-N`), read with `auto log --run N`; an
**album run** is a `studio auto album` (branch `auto-album/run-N`), read with its own route `auto log --album-run N`;
**before and after** means before and after one album run in the same project.

## Clarifications

### Session 2026-12-22

- Q: If the song route's text output contains nothing (only JSON is produced), does the text comparison still count? →
  A: No; the test requires both forms to be non-empty, so an empty text output fails instead of passing trivially.
- Q: Is the album run's own number also 1? → A: Yes; song and album runs are numbered separately, so the album run in
  this project is album run 1 (MG-1137 A6).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An album run leaves the song run's log exactly as it was (Priority: P1)

A musician has a song run 1 in a project and reads its log. They then run `studio auto album` in the same project. Reading
`auto log --run 1` again gives exactly the same bytes, both the machine-readable (JSON) output and the plain text output.

**Why this priority**: AC-2.

**Independent Test**: CTest `cli.auto_log_run_compat`.

**Acceptance Scenarios**:

1. **Given** song run 1 (offline), **When** `auto log --run 1` is read as JSON and as text before and after an offline
   clean-4 album run, **Then** each pair is byte-identical (line endings normalised only).

---

### User Story 2 - The album run has its own route, and the song route stays a song route (Priority: P1)

The album run is read through `auto log --album-run 1`: the output marks itself as an album run and holds the album's stop
record and no song run end. The song route `--run 1` carries no album marker and no album stop. The command catalogue
documents `run` and `album_run` as separate selectors.

**Why this priority**: AC-1, the dedicated route and the compatibility assertion.

**Independent Test**: part of `cli.auto_log_run_compat`.

**Acceptance Scenarios**:

1. **Given** the album run, **When** `auto log --album-run 1` runs, **Then** exit 0, album_run true, exactly one album_stop
   record and no run_end record.
2. **Given** the same project, **When** `auto log --run 1` runs after the album run, **Then** it has no album_run field,
   no album_stop record and at least one run_end record.
3. **Given** the command catalogue, **When** `auto log` is read, **Then** its parameters list both `run` and `album_run`
   and neither is required.

### Edge Cases

- The plain text output may include no machine paths; if it does, they are the same project path both times, so the
  comparison still holds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST run the real studio binary offline, with no provider and no spend.
- **FR-002**: It MUST compare `auto log --run 1` before and after one album run, as JSON and as text, byte for byte
  (only `\r\n` normalised to `\n`).
- **FR-003**: It MUST assert the album route reads the album log (album_run true, one album_stop, no run_end).
- **FR-004**: It MUST assert the song route after the album run has no album_run field and no album_stop, and at least one
  run_end.
- **FR-005**: It MUST assert the catalogue lists `run` and `album_run` for `auto log` and requires neither.
- **FR-006**: No product code, MG-1137 test or golden changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 output forms of `auto log --run 1` are byte-identical before and after.
- **SC-002**: The album route shows exactly 1 album stop and 0 song run ends; the song route 0 album stops.

## Assumptions

- Inputs are MG-1137's (main-01, `auto run --plan main-01` offline, clean-4 album brief, seed 1, fixed clock, two
  iterations).
- Plain text output is the command without `--json`.
