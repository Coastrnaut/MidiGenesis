# Research: MG-3620 MGChart reader diagnostics

Backfilled on 2026-12-18 under the 12-17 rule that every feature needs its spec files. It records the decisions that the
built code on origin/proto/1217 (08098016e) already carries; it changes no requirement and no number.

## R1. Diagnose the finished document, never the reader

- **Decision**: one pass, `readerDiagnostics(const ChartDocument&)` in src/mgl/chart_diagnose.cpp, reads the document the
  reader already built and returns findings. The reader and the expansion are not changed by step 1.
- **Rationale**: FR-9 and SC-2 require the exported MIDI bytes of every fixture to stay the same. A pass that only reads
  cannot change them, and the MIDI golden (tests/fixtures/chart_diag/midi-golden.tsv, recorded from f17955914 before the
  change) proves it.
- **Alternatives considered**: warnings raised inside the reader. Rejected: every reader edit risks the exported bytes,
  and the reader has no view of the whole pattern (FR-3 needs the earlier M lines of the pattern).

## R2. Replace the generic error on the same line for FR-6 and FR-7

- **Decision**: `mergeReaderDiagnostics` appends the warnings after the expansion remarks. On a line where the reader
  already refuses a `+N` number or a funk-only form, it replaces the generic reader error(s) of that line with one error
  carrying the new code.
- **Rationale**: the chart is refused exactly as before (same lines, same exit), but the writer reads one message that
  says what to write instead (FR-8). Acceptance is unchanged.
- **Alternatives considered**: an extra error next to the generic one. Rejected: it doubles the error count and the
  first error, which the refusal text shows, would still be the generic one.

## R3. One text form for people and judges

- **Decision**: `diagnosticLine` prints `<severity> <code>: line N: <message>`. JSON findings keep the fields every chart
  check finding has (code, severity, phase, line, col, end_col, message, excerpt).
- **Rationale**: Music's judges route by severity (scenario 3). The leading word and the stable code are enough to route
  text lines, and JSON readers need no new field.

## R4. Version the finding list, not the reader

- **Decision**: the check rules move to `mgchart-check/3` (version-1 charts) and `mgchart-check/4` (version-2 charts).
  Step 2 adds `mgchart-check/5` for CHART 3 charts. MG-3695 later added one warning and moved CHART 3 to
  `mgchart-check/6` (include/midigenesis/mgl/chart_check.h); that is MG-3695's change, not this feature's.
- **Rationale**: CLAUDE.md requires a version change for any change of a recorded output; the finding list is one.

## R5. Step 2 behind `CHART 3` only (owner decision 126)

- **Decision**: every new meaning (FR-11..FR-17) is switched on only when the chart declares `CHART 3`
  (`ChartDocument::version >= 3`). Charts with no version or with `CHART 2` read, expand and export as before.
- **Rationale**: SC-4 requires byte-identical MIDI for every existing chart, including the 200 installed funk charts.
  An opt-in version is the only way to change meanings without moving any existing song.
- **Alternatives considered**: a reader flag per rule on the command line. Rejected: the chart would no longer say how
  it is read, and the same text could give two songs.

## R6. F13 lossless readback in the same id

- **Decision**: the F13 rules (FR-20..FR-24) are tested by one sweep, `core.chart_lossless`, over every repository
  chart fixture, with the 200 installed charts swept locally (counts only).
- **Rationale**: the extract/write round trip is a reader property; keeping it under MG-3620 kept one MIDI golden.

## R7. Proposal selector as a library (amendment 001)

- **Decision**: `selectProposals` (include/midigenesis/mgl/chart_select.h) is a Qt-free core function with schema
  `mg.chart.selection/1`, not a CLI or MCP command.
- **Rationale**: closing T009 needed the rule, not a new public contract (a new command would need a new id).
