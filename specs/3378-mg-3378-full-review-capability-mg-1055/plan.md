# Implementation Plan: MG-3378 Separate note, pedal-sustained and arrangement durations

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The playing report (src/analysis/playing_report.cpp, MG-3056) already measures, per track, ticks that sound, are held by
the pedal, are shortened or rest, inside a range from 0 (or the scope start) to `song.endTick()` (max of note and section
end, core/score.h:144). This feature keeps those ticks and also reports them as beats and seconds, adds the arrangement
length of the range, and adds the same separation to the `note.hanging` finding in src/shell/inspector.cpp.

## Technical Context

**Language/Version**: C++20, mg_core (src/analysis, src/shell are Qt-free). **Dependencies**: `TimeMap::tickToSeconds`
(core/time.h:88), `beatsAt` (playing_report.cpp:60, per span). **Storage**: none (read-only reports). **Testing**:
`playing_report_check` (tests/analysis/CMakeLists.txt:3) gains case `durations`; `inspector_findings_check`
(tests/inspector_findings.cmake) gains case `durations`; one planted-fault case. **Constraints**: offline, deterministic,
existing fields and shares unchanged. **Scale**: two reports.

## Constitution Check

Qt-free core: PASS (no Qt includes added; src/gui/panels.cpp:339 only shows the text). Offline, read-only: PASS. Fixture
change explicit (hanging_note.findings.json, FR-005): PASS. No metric registry rows: PASS. Post-design: PASS.

## Design

- `PlayingTrack` (include/midigenesis/analysis/playing_report.h:20) adds `noteBeats, noteSeconds, pedalSustainedBeats,
  pedalSustainedSeconds`. (Changed 2026-12-31: the pedal-sustained part of a gap is the pedal span that was
  down where the last note ended, cut at its lift, the next start and the scope's end; for the gap at the start of a scope the last
  note end is looked up in the whole track.) In `measure` (playing_report.cpp:99) keep the spans counted as held and the
  sounding spans (range minus held, shortened and rest spans); sum `beatsAt` per span and `tickToSeconds(to) -
  tickToSeconds(from)` per span.
- `PlayingReport` adds `arrangementBeats, arrangementSeconds` for the range (set in `playingReport`, line 158).
- JSON (line 172) adds `note_beats`, `note_seconds`, `pedal_sustained_beats`, `pedal_sustained_seconds` per track and
  `arrangement_beats`, `arrangement_seconds` at the top; `about` names them apart. Text (line 220) adds one clause.
- Inspector (src/shell/inspector.cpp:421 located case): `f.extra["durations"] = {imported_beats, repaired_beats,
  pedal_sustained_beats, arrangement_beats}`; pedal after the proposed end until the pedal lifts (or the song end) via
  the track's CC64 events; not-located cases (358, 401) add `{arrangement_beats}` only.
- Two goldens change, each named with its old and new value in spec FR-005: tests/fixtures/inspector_findings/hanging_note.findings.json and
  the two pins of tests/cli/studio/album_export/r6_studio_analyze_composite.cmake.

## Project Structure

```text
include/midigenesis/analysis/playing_report.h
src/analysis/playing_report.cpp
src/shell/inspector.cpp
tests/analysis/playing_report_check.cpp, tests/analysis/CMakeLists.txt
tests/core_standalone/inspector_findings_check.cpp, tests/inspector_findings.cmake
tests/fixtures/inspector_findings/hanging_note.findings.json
```

## Complexity Tracking

None.
