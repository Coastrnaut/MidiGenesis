# Feature Specification: Export summarises unplayed authored controls; --strict-warnings and a chart lint

**Feature Branch**: `feat/mg-3742-3764-export`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3742 (Music suggestion batch 2, owner decision 306; MS-13 from Music's test drive finding F#9 and
lesson L#5). Acceptance: AC-1 a planted chart with 20 controls outside any note prints a summary count of 20 and exits 0.
AC-2 with --strict-warnings it exits non-zero. AC-3 the lint lists the same 20.

## Background

`midigenesis midi-export FILE.mgchart --dialect funk|industrial --out F.mid` writes the chart's MIDI and prints the
chart reader's warnings on standard error only. In Music's test drive one delivered song had 20 authored dips that are
never played (`chart.control.outside`), another 7 velocity marks that are never carried (`chart.velocity.not_carried`),
and the export still returned 0 with nothing on standard output. Authors and batch scripts missed them. Planted
fixtures only: no delivered song, chart or title is used by this feature.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Which warnings count as "authored controls that are never played"? → A: exactly these reader codes:
  `chart.control.outside`, `chart.control.ramp_past_end`, `chart.velocity.not_carried`, `chart.velocity.rest_only` and
  `chart.mark.short_ignored`. Each finding counts once. Other warnings count only in the total warning count.
- Q: Where does the summary go? → A: one line on standard output after a successful write:
  `midi-export: warnings=<W> unplayed_controls=<U>` followed by ` (<code>=<n> ...)` for each unplayed code with a
  count above 0, in the order of the list above. Standard error keeps every warning line as today.
- Q: What does `--strict-warnings` do with a warning? → A: refuses before anything is written: exit 5 with
  `error: --strict-warnings: <W> warning(s), <U> unplayed authored control(s); nothing written`. With no warning it
  behaves exactly like the export without the flag. It also applies with `--reader-check` (the report is not printed).
- Q: What does the lint look like? → A: `midigenesis chart lint FILE.mgchart --dialect funk|industrial [--json]`, read
  only. Text: one line per finding, `<code> line <N>: <message>`, in source order, then `lint: unplayed_controls=<U>`.
  JSON: `{"schema":"mg.chart.lint/1","source_sha256":...,"unplayed_controls":U,"findings":[{"code","line","message"}]}`.
  Exit 0 when U is 0, 5 when U > 0, 2 usage, 3 unreadable file, 4 a chart that cannot be read (fatal or error).
- Q: What is counted in `warnings=`? → A: the warning lines the export already prints on standard error: reader
  diagnostics of severity warning plus the chart's own problem lines of severity warning; notes are not counted. With
  `--legacy-reader` each tolerated error also counts as a warning.
- Q: Is the summary printed with `--reader-check`? → A: no; `--reader-check` keeps its single JSON object on standard
  output unchanged (it writes no MIDI). `--strict-warnings` still refuses there with exit 5 when a warning exists.
- Q: Does the lint list other warnings? → A: no; it lists exactly the unplayed-control findings that the export counts,
  so the two numbers always agree (AC-3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See unplayed controls in the export summary (Priority: P1)

An author exports a chart and sees on standard output how many authored controls the MIDI does not play.

**Why this priority**: the silent loss of authored dynamics is the reported problem.

**Independent Test**: export a planted chart with 20 dips after the last note of their pattern; read standard output.

**Acceptance Scenarios**:

1. **Given** a planted chart with 20 controls outside any note, **When** it is exported, **Then** standard output has
   `unplayed_controls=20`, the MIDI is written and the exit code is 0.
2. **Given** a planted chart with no warnings, **When** it is exported, **Then** standard output has `warnings=0
   unplayed_controls=0` and the MIDI bytes equal those written before this feature.

### User Story 2 - Fail a batch on any warning (Priority: P2)

A batch script passes `--strict-warnings` so that a warning stops the run.

**Independent Test**: export the same planted chart with `--strict-warnings`.

**Acceptance Scenarios**:

1. **Given** the planted chart of story 1, **When** it is exported with `--strict-warnings`, **Then** the exit code is 5
   and no MIDI file is written.
2. **Given** a chart without warnings, **When** it is exported with `--strict-warnings`, **Then** the exit code is 0 and
   the bytes equal the export without the flag.

### User Story 3 - Lint a chart before export (Priority: P2)

An author lists the unplayed controls with their lines before exporting.

**Independent Test**: run `chart lint` on the planted chart.

**Acceptance Scenarios**:

1. **Given** the planted chart, **When** it is linted, **Then** 20 `chart.control.outside` lines are listed with their
   line numbers, the summary says `unplayed_controls=20` and the exit code is 5.
2. **Given** a clean chart, **When** it is linted, **Then** nothing is listed, `unplayed_controls=0`, exit 0.
3. **Given** the same chart, **When** it is linted twice with `--json`, **Then** both outputs are byte-identical.

### Edge Cases

- A chart that the reader refuses (an error line): export and lint exit 4 as export does today; no summary.
- `--strict-warnings` together with `--legacy-reader`: tolerated errors count as warnings, so the export refuses.
- A path that does not exist: exit 3. Missing `--dialect`: exit 2.
- Warnings that are not unplayed controls (for example an unused pattern) count in `warnings=` only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A successful chart export MUST print one summary line on standard output with the total warning count
  and the unplayed-control count (codes listed in Clarifications), with per-code counts above 0.
- **FR-002**: The exported MIDI bytes and the standard error lines MUST NOT change because of the summary.
- **FR-003**: `--strict-warnings` MUST make an export with at least one warning exit 5 and write no file (MIDI or
  occurrence sidecar); without warnings it MUST change nothing.
- **FR-004**: `midigenesis chart lint FILE --dialect D [--json]` MUST list exactly the unplayed-control findings the
  export counts, with code, line and message, read only, with the exit codes of Clarifications.
- **FR-005**: The lint's JSON MUST be deterministic (same input, same bytes).
- **FR-006**: The usage text MUST name `--strict-warnings` and `chart lint`.

### Key Entities

- **Unplayed-control finding**: a reader warning with one of the five codes; has code, line and message.

## Success Criteria *(mandatory)*

- **SC-001**: For the planted 20-dip chart the export prints `unplayed_controls=20` and exits 0 (AC-1).
- **SC-002**: With `--strict-warnings` the same export exits 5 and writes nothing (AC-2).
- **SC-003**: The lint lists the same 20 findings and its count equals the export's (AC-3).
- **SC-004**: A clean chart's MIDI is byte-identical with and without this feature's flags.

## Assumptions

- Test name: `cli.chart_control_warnings` (planted fixtures written by the test; no delivered song).
- The reader's own warnings are not changed; this feature only counts and lists them.
- MCP tools are unchanged (the MCP export already returns its warnings list).
