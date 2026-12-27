# Implementation Plan: MG-4193 MIDI export never changes a value without saying so

**Branch**: `fix/midi-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MIDI writer limits every value to its MIDI range instead of cutting it to seven bits, and records each value it
limited in the export report. The report's lines reach every export that already prints them.

## Technical Context

**Language/Version**: C++20, CMake presets (Windows primary)
**Primary Dependencies**: mg_core only (src/midi, src/export); no Qt in the writer
**Storage**: none (MIDI files written as today)
**Testing**: one core program (`core.midi_value_limits`) and one CLI script (`cli.midi_value_limits`)
**Target Platform**: Windows x64 (Linux and macOS development platforms; no platform code)
**Constraints**: bytes of valid songs unchanged (FR-004); the writer's events are the same with or without a report

## Constitution Check

- Qt-free core: the writer and the report stay in mg_core. Pass.
- Offline, no provider, no MGL schema or grammar change, no metric change. Pass.
- Byte stability of valid songs is proven against the gated base programs (research.md). Pass.

## Design

1. include/midigenesis/midi/smf.h: `struct SmfValueLimit { int track; std::string trackName; std::string kind; int number;
   StableId noteId; Tick tick; std::string position; int value; int written; };` and `std::vector<SmfValueLimit> limited;`
   in SmfExportReport after agent-spec-2's `muted` (MG-4195; before it is merged, after `tuningGaps`), plus
   `std::vector<std::string> limitLines() const` (at most 100 lines and one count line). describe() is unchanged, so the
   rewrite indexes of makeExportDropReport stay valid.
2. src/midi/smf.cpp compositionToSmf, the control switch (about 625-638) and the note loop (about 646-650): a local
   `fit(value, lo, hi, kind, number, noteId, tick)` returns the clamped value and, when it differs and a report is given,
   appends a SmfValueLimit (position from `formatPosition(c.timeMap.positionAt(tick))`, 1-based in the line). Ranges:
   program, controller number and value, channel pressure, poly pressure key and value 0..127; pitch bend -8192..8191;
   velocity 1..127; release velocity: 0 stays the unset default 64 without a record, 1..127 as written, above 127 gives
   127 with a record, below 0 gives 64 with a record ("not set"). Note keys keep `& 0x7F` (out of scope, open point).
3. src/export/package.cpp midiExportReportLines: after the key lines, `midi_value_limited: <line>` for each limitLines()
   entry, and `export_drop: value_limited=N` in kind-name order (after key_change, before same_pitch_overlap);
   midiExportReportText's item count adds `limited.size()`; makeExportDropReport adds one item per limited value
   (kind `value_limited`, action `changed`, track, tick, pitch -1 or the note key, detail = the line).
4. Readers: every export path prints midiExportReportText already (src/cli/main.cpp, lanes_cli.cpp, mgl_cli.cpp, ws_cli.cpp,
   studio_album_export.cpp through describe(); the album path is checked in tasks).

## Project Structure

```text
include/midigenesis/midi/smf.h            EDIT SmfValueLimit, SmfExportReport::limited, limitLines()
src/midi/smf.cpp                          EDIT fit() in the control and note writes; limitLines()
src/export/package.cpp                    EDIT report lines, count, drop items
tests/core_standalone/midi_value_limits_check.cpp   NEW core cases + PF-1 (seven-bit cut)
tests/cli/midi_value_limits.cmake         NEW midigenesis export on the two committed projects, base SHA check
tests/fixtures/midi_export/value-limits-bad.mgproj, value-limits-good.mgproj   NEW (made from the 4140 fixture)
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt   EDIT registration
docs/cli/README.md                        EDIT the new line
```
