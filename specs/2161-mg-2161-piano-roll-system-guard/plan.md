# Implementation Plan: Drag refusal on a track change and engine overlaps

**Branch**: `feat/b1000-studio-edit-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The roll view gets one method that ends a held gesture and reports the two tracks. The two places where the active track changes
call it first: the view's own Alt+Up/Down and the editor's refresh. A core test runs every engine through preview, export, import,
decompile and compile.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the view; the engine check is Qt-free
**Primary Dependencies**: `LayeredRollWidget`, `LayeredRollEditor`, `gen::previewStrategy`, `midi::compositionToSmf`,
`mgl::decompileMidi`, `mgl::foldOverflowLanes`
**Storage**: none
**Testing**: `backlog.cap_0529.ac01_refuse_drag_on_active_track_change` (Qt, offscreen) and
`backlog.cap_0529.ac02_no_same_pitch_overlaps_from_engines` (core)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: desktop application and core library test
**Performance Goals**: the engine check runs within the 300 s test limit
**Constraints**: FR-007: no change under src/generators, src/midi or src/mgl
**Scale/Scope**: about 40 lines of view code, one new test program, one list file

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: the new core test links mg_core only. Offline: nothing is sent. One song service: the refused drag never reaches
  the edit sink. Frozen outputs: none change.

No violation to justify.

## Project Structure

```text
src/gui/pianoroll_raster.{h,cpp}   refuseGestureForTrackChange; no pointer hint while the button is held
src/gui/pianoroll_edit.cpp         refresh calls it before the scene is replaced
tests/gui/test_layered_roll_move.cpp                        activeTrackChangeRefusesDrag
tests/core_standalone/engine_overlap_check.cpp              the engine check
tests/fixtures/pianoroll/engine_same_pitch_overlaps.txt     the engine list
tests/core/CMakeLists.txt, tests/qt/CMakeLists.txt          registrations
```

**Structure Decision**: the editor knows every way the active track changes (all end in its refresh), so one call there covers FR-004.

## Complexity Tracking

None.
