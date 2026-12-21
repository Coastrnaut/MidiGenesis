# Implementation Plan: Pad and bass degeneracy guard

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`PadBassFinding`, `padBassFindings(notes, timeMap, startBar, bars)`, `guardPadBassLine(notes, ctx, startBar, bars, low,
high)` and `ComposeRequest::guardPadBass` in `include/midigenesis/generators/song.h`, implemented in
`src/generators/song.cpp` (no new source file). In `composeSong`, after a Pad or Bass section's notes are made and only
with the flag, the repair runs unless the engine id contains "pedal" or "drone". One core test, written and compiled,
not run. AC-1 goes to the GUI lane.

## Technical Context

C++20, `mg_core`. Test `pad_bass_guard_check` (`backlog.cap_0182.ac02_pad_bass_degeneracy_guard`,
`tests/generators/CMakeLists.txt`).

## Constitution Check

| Principle | Status |
|---|---|
| I-III | Pass (opt-in flag, functions beside the song engine) |
| IV. MIDI correctness | Pass: register kept, positive durations |
| V. Test-first | Deviation by owner direction (written, not run) |
| VI-VII | Pass |

## Every route (amendment 004, 2026-12-21)

The setting travels as song metadata (`padBassGuardOf`, `storePadBassGuard`, `padBassGuardFor` in
`include/midigenesis/generators/song.h`). `guardPadBassTrack` repairs a whole track by spans, reads fixed notes and never
changes them. It is called where notes are written: the MGL compiler, the transaction, region regeneration, scoped writes, the pipeline
and new parts; whole songs (window, AI path, song-from-source, recipes) go through `composeSong`. Risk: an existing output
changes; every call is behind the setting and the byte comparison with the guard off is part of the test.

## Requests and decisions

- GUI lane: AC-1 preview cancellation (`backlog.cap_0182.ac01_cancelled_preview_result_dropped`).
- Lead decision: the guard on by default (would move song fixtures with degenerate pad or bass lines).
- CLI/MGL/MCP: a switch for `guardPadBass`. Lead: audit rows.
