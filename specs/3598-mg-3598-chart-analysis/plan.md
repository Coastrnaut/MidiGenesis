# Implementation Plan: MG-3598 Read-only chart analysis

**Spec**: [spec.md](spec.md) | **Date**: 2026-12-15 | **Landed**: 4a5320d25 (on main from 9deed70b4)

Written after the code landed (owner decision 97 short spec), from spec.md and the code. It describes what was built.

## Summary

One Qt-free core function, `analyzeChart(source, dialect, options)` in `src/analysis/chart_analysis.cpp`, returns
one `mg.chart.analysis/1` object. The studio command `studio chart analyze` and the read-only MCP tool `chart.analyze`
return that object unchanged.

How it works:
- The chart text is read and expanded into a temporary score with the existing chart reader, expansion and
  `toComposition` (MG-3570/3571). Nothing is written; the input is a `string_view`.
- Refusals: empty or unreadable chart, no sounding notes, over 262144 bytes, 50000 notes or 512 sections, a missing or
  unknown weight profile, `loop_bars` outside 1..4096, malformed references.
- Reader problems are reported as a count (`diagnostics`).
- The key is estimated from pitched notes only (`KeyEvidence::NotesOnly`), and only with three or more pitch classes;
  otherwise `unknown`. There is no chord map.
- Metrics come from the existing `computeMetrics`. Metrics without evidence in a chart (energy and dynamic arc, and
  others when their population is empty) are reported as `unknown` and are excluded from the composite.
- The composite `C_W` names its weight profile, basis, coverage and excluded metrics.
- Each lead lane (role Lead, or lane code LEAD, LEAD2, SOLO, GTS) is reported on its own, silent leads included. The
  top note per onset is used. A step is one or two semitones; repeated notes do not count as moves. The flag
  `possible_arpeggio_only` needs at least four onsets, no steps and exactly one triad's pitch classes.
- Sections report onsets and notes per bar. Used patterns report `loop_drift` only when `loop_bars` is given.
- Likeness compares the six-interval fingerprints (`screenOriginality`) against at most eight inline references whose
  provenance is `original` or `approved:<reason>`. With no references or too little data it is `unknown`. No source
  excerpt is returned.

## Technical Context

C++20, mg_core only (Qt-free); no provider, no network, no project write. CLI: `src/cli/studio/studio_chart.cpp`
(reads the chart and an optional references file through the studio's guarded file read). MCP:
`src/mcp/tools/mgl_tools.cpp` (inline sources only, `SideEffect::ReadOnly`). Tests (`tests/mgl/chart_analysis_check.cpp`, fixtures `tests/fixtures/chart/industrial-035.mgchart`,
`funk-002.mgchart`): `mgl.chart_analysis` (core), `cli.studio.chart_analyze` (studio success path and references file),
`mgl.chart_analysis_planted_corpus` (the corpus routine on a planted manifest). The 400-chart run is the unregistered
`corpus` case, run as a development run (C:/GIT/MidiGenesis-tmp/f6-corpus).

## Constitution check

- Qt-free core and offline default: pass (core function, no network).
- Read-only: pass (no workspace or file write; MCP side effect ReadOnly, asserted by the test).
- Test first: not followed. The test was written with the code in one commit.
