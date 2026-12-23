# Implementation Plan: Seam reading with an onset window (MG-1983)

**Branch**: `feat/r7-g147-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free, src/analysis, outside the frozen code files): `analysis::onsetWindowReading(song, window)` in
`include/midigenesis/analysis/seam_onset_window.h` / `src/analysis/seam_onset_window.cpp` (schema
`mg.seam_onset_window/1`). It copies the song, moves each onset within `window` ticks of a section boundary (section
start after tick 0; nearest boundary, earlier on a tie) to that boundary with its duration kept, counts the moved
onsets per boundary, and reads the frozen MG-756 seam measures on the copy. CLI: new read-only command
`studio album seam-window --track ID [--onset-window TICKS] [--album TOKEN]` in
`src/cli/studio/studio_album_seam_window.cpp`; the CLI calls only the new core function and holds no frozen-seam pattern.
Test: G147 driver mode `seamwindow` -> `cli.studio.album_seam_onset_window`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (seam measures, humaniser options), mg_studio_cli
**Storage**: none | **Testing**: CTest in-process driver | **Target Platform**: Windows x64 (+ Linux, macOS dev)
**Project Type**: library + CLI | **Constraints**: frozen seam code files untouched (governance.r6_seam_contract_frozen);
E17 not rerun; window 0..480, default `HumanizeOptions{}.maxOffsetTicks` (20) | **Scale/Scope**: one song per call

## Constitution Check

- Qt-free core, offline, deterministic, read-only. Pass.
- Frozen measures and E17 unchanged; the window lives outside the frozen files. Pass.
- New command regenerated in catalogues, interface index and parity map. Pass.
- No metric registry rows (decision 325). Pass.

## Project Structure

```text
include/midigenesis/analysis/seam_onset_window.h, src/analysis/seam_onset_window.cpp
src/cli/studio/studio_album_seam_window.cpp, studio_core.h, studio_commands.cpp
tests/cli/studio/album_g147/album_g147_check.cpp, tests/core/CMakeLists.txt, core-step-dropped-tests.tsv,
tests/cli/studio/parity/parity-map.json; generated catalogues
```

## Complexity Tracking

None.
