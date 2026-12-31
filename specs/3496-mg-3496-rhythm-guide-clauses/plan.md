# Implementation Plan: MG-3496

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-13

Core (Qt-free) `include/midigenesis/generators/rhythm_guide.h`, `src/generators/textures/rhythm_guide.cpp`: applyBeatFeel,
GuidedBassControls::maxNotes + GuidedBassReport, mergeScoped, swingRegions, measureBassLag. Song route:
`ComposeRequest::kickBassBudget` with report notes (`src/generators/song.cpp`, `include/midigenesis/generators/song.h`);
package keys in `src/export/package.cpp`. CLI `src/cli/main.cpp`: beat-feel, bass-lag, generate --kick-bass/--bass-budget;
README rows. Order sites: two sort rows. Tests: `tests/core_standalone/rhythm_guide_clauses_check.cpp` (six parts,
`tests/rhythm_guide.cmake`), `tests/cli/beat_feel.cmake`.

Requirement to code (moved from spec.md, reader acac 2026-12-23): FR-001 applyBeatFeel; FR-002 GuidedBassControls::maxNotes
and GuidedBassReport; FR-003 mergeScoped; FR-004 swingRegions; FR-005 measureBassLag. 30 ms in ticks:
`secondsToTick(tickToSeconds(t) + ms)` at the note's own tick t.

2026-12-31: `BassLagReport` gets the kick counts and the ranges in ticks and ms, `SwingRegionResult` the locked notes; the lines of
`bass-lag` and `beat-feel --regions` in `src/cli/main.cpp` show them. Notes, songs and every other output stay as they are.
