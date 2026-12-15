# Tasks: MG-3598 Read-only chart analysis

**Input**: spec.md, plan.md. Written after the code landed (4a5320d25); a task is ticked only when its code is on
main and, for a check, a named test passed in a recorded gate run.

## Implementation (landed in 4a5320d25)

- [x] T001 Core `analyzeChart` and `leadObservation` in src/analysis/chart_analysis.cpp with the refusals, metrics, composite, leads, sections, loop drift and likeness of the spec (Contract 1-4)
- [x] T002 `studio chart analyze FILE --dialect --weights [--loop-bars] [--references]` in src/cli/studio/studio_chart.cpp, with catalog entry and output schema (Contract 5)
- [x] T003 Read-only MCP tool `chart.analyze` with inline references in src/mcp/tools/mgl_tools.cpp (Contract 5)
- [x] T004 Generated catalogs, parity and coverage maps, tool census and free-text boundary rows updated

## Checks

- [x] T005 `mgl.chart_analysis` (tests/mgl/chart_analysis_check.cpp): empty input, percussion-only and single-instrument inputs with unknown metrics, three leads, triad versus non-triad, loop drift, unknown weights and bad loop_bars refused, malformed and self references, MCP output equal to the core object, repeat run identical. Passed in gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4)
- [x] T006 Exercise all 400 supplied local charts by dialect, reporting process outcomes and missing inputs separately (spec Verification, SC-003). Development run (not a registered test): `mg_core_tests chart_analysis_check corpus` over proof-A-results-v2 `industrial.tsv` and `funk.tsv`, output C:/GIT/MidiGenesis-tmp/f6-corpus (README.txt, analysis.tsv, summary.txt, SHA256SUMS). Per dialect 200 songs, 0 missing inputs, 200 analysed, 0 refused, 200 repeat-equal, 200 self overlap 1.0; slowest 84.3 ms. The same routine on a planted manifest (two fixtures, a missing file, an empty chart) is the registered test `mgl.chart_analysis_planted_corpus`
- [x] T007 A test of the `studio chart analyze` success path and its references file (the CLI object equal to the core object): `cli.studio.chart_analyze` (tests/mgl/chart_analysis_check.cpp case `cli`), also checking an unapproved reference and a non-array references file are refused and the chart file keeps its bytes. `mgl.chart_analysis` is now judged by its `chart_analysis_check core: OK` line as well as its exit code
