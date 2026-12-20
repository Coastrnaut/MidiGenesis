# Feature Specification: MGL lint shows each problem once; decompile writes whole tempos

**Feature Branch**: `feat/g011-mgl`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-1723 (CAP-0264; bug audit F4-12, F4-16, F8-18, L6-03; nearest MG-201, MG-881). AC-1: `mgl
validate PLAN --lint` reports each problem once and ends with one summary line whose error and warning counts equal the
problems listed (test `backlog.cap_0264.ac01_lint_summary_counts_match`). AC-2: decompiling a 112 BPM file prints
`TEMPO 112` with no float noise, and lint keeps a flat note spelling as written (test
`backlog.cap_0264.ac02_decompile_whole_tempo`). AC-3 is merged into AC-2 and AC-4 into AC-1.

## Background

Today `midigenesis mgl validate PLAN --lint` prints the validation diagnostics, then the lint findings, then two
summaries. The second example of the MGL grammar guide prints its CADENCE problem twice (`mgl.compile.no_effect` and
`lint.directive.no_effect`) and ends with `lint FILE errors=0 warnings=2` followed by `ok FILE warnings=1 notes=0`;
`examples/morning_canon.mgl` ends with `lint ... warnings=5` and then `ok ... warnings=0`. A reader cannot tell which
count applies. `midigenesis mgl decompile` of a song written at 112 BPM prints `TEMPO 112.00005973336519` because the
MIDI file stores whole microseconds per quarter note, and the lint names a theme note written `Bb4` as `A#4`.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Do `flag:` lines (MG-1982) and `skipped RULE` lines count in the summary? → A: no; they are not problems. They are
  printed before the summary line, which stays last (FR-002).
- Q: What happens with `--lint` when the plan does not parse at all? → A: unchanged: the parse errors are printed and
  the run exits 4 with no lint and no summary, as today (FR-003).
- Q: Which streams carry the lines? → A: unchanged: validation diagnostics on standard error, lint findings and the
  summary on standard output; the summary counts both (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One line per problem and one summary (Priority: P1)

An operator or a model checks a plan with `mgl validate PLAN --lint` and reads one line per problem and one final
summary whose counts match the lines above it.

**Why this priority**: two contradictory totals and doubled lines cost repair turns and mislead the reader (F4-12,
F8-18).

**Independent Test**: run `--lint` on the grammar guide's second example and on morning_canon; count the problem lines
and compare them with the final line.

**Acceptance Scenarios**:

1. **Given** the grammar guide's second example, **When** `mgl validate --lint` runs, **Then** the CADENCE problem is
   printed once (as `lint.directive.no_effect` with its fix), and the output ends with exactly one summary line
   `lint FILE errors=0 warnings=2 notes=0` (AC-1).
2. **Given** `examples/morning_canon.mgl`, **When** `--lint` runs, **Then** the only summary line is the last line and
   its warning count equals the five warning lines listed.
3. **Given** a plan whose validation fails, **When** `--lint` runs, **Then** the validation errors and the lint findings
   are listed, the summary counts them all, and the exit code is unchanged.
4. **Given** a plan without `--lint`, **When** `mgl validate` runs, **Then** the output is unchanged (`ok FILE
   warnings=W notes=N`).

### User Story 2 - Decompiled tempos and lint note names read as written (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a MIDI file written at 112 BPM, **When** `mgl decompile` runs, **Then** the plan says `TEMPO 112` (AC-2).
2. **Given** a tempo whose microseconds are not a whole-number BPM (for example 60,000,000 / 437,500 = 137.142857...),
   **When** decompiled, **Then** the plan says the shortest decimal (at most 3 places) that compiles back to the same
   microseconds, and, when none exists, today's behaviour applies (the exact value, else `mgl.decompile.unrepresentable`).
3. **Given** a plan in KEY F_MAJOR whose THEME motif is written `Bb4` on a strong beat over a chord without B flat,
   **When** `--lint` runs, **Then** the finding names the note `Bb4` (AC-2, merged AC-3).

### Edge Cases

- Two validation diagnostics with the same code, line, column and message are printed once and counted once.
- A lint finding that repeats a validation diagnostic (the pairs `mgl.compile.no_effect` / `lint.directive.no_effect`
  and `mgl.compile.theme_loop` / `lint.theme.loop_length` on the same line) is printed once, as the lint finding,
  because the lint line carries the fix.
- `--lint --json` keeps its structured report shape (`findings`, `validation`, `validationOk`); it is not text.
- `mgl.decompile` round trips stay exact: a decompiled tempo always compiles back to the same microseconds.
- Interval motifs and transformed themes, whose notes are not written as names, keep the existing sharp spelling.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In text mode, `mgl validate PLAN --lint` MUST print each problem once: identical validation diagnostics
  (code, line, column, message) once, and a validation diagnostic that a paired lint rule repeats on the same line only
  as the lint finding.
- **FR-002**: In text mode, `--lint` MUST end with exactly one summary line `lint FILE errors=E warnings=W notes=N`, where
  E, W and N count the error, warning and note lines printed above it (validation and lint together); the separate
  `ok FILE ...` line is no longer printed with `--lint`.
- **FR-003**: The exit codes of `mgl validate` with and without `--lint` MUST be unchanged.
- **FR-004**: `mgl decompile` MUST write a tempo as the shortest decimal with at most 3 places whose compiled
  microseconds per quarter note equal the file's; otherwise it keeps today's behaviour (the exact value when it
  compiles back to the same microseconds, else `mgl.decompile.unrepresentable`).
- **FR-005**: A lint finding about a theme note that the plan writes as a note name MUST name it as written (`Bb4`
  stays `Bb4`).
- **FR-006**: The MGL guides (README, ai-composer S2 example) MUST describe the single summary line, and the MGL
  versioning record MUST list both output changes with a version-corpus note.

### Key Entities

- **Summary line**: the last line of a `--lint` run; counts of errors, warnings and notes listed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the grammar guide's second example and morning_canon, the number of problem lines of each severity
  equals the summary counts, and exactly one summary line is printed (test
  `backlog.cap_0264.ac01_lint_summary_counts_match`).
- **SC-002**: A 112 BPM file decompiles to `TEMPO 112`; a 72 BPM file to `TEMPO 72` (test
  `backlog.cap_0264.ac02_decompile_whole_tempo`).
- **SC-003**: The flat-key planted plan's lint finding contains `Bb4` and not `A#4`.
- **SC-004**: Every existing MGL decompile round-trip test passes unchanged.

## Assumptions

- The lint line is kept over the paired validation line because it carries the fix hint (reversible lead decision).
- The JSON outputs are unchanged; the feature concerns the text a person reads.
- Decompile pitch spelling in flat keys (also in F4-16) is out of scope; only the lint finding text changes.
- The change is recorded in docs/mgl/grammar/versioning.md as an output change of MGL 1 (no grammar change).
