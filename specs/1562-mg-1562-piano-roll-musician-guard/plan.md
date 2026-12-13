# Implementation Plan: Piano roll musician guard

**Branch**: `feat/b1000-studio-edit-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The wheel navigator remembers the last scroll direction and the widget tells it whether an event continues that scroll. The editor
keeps the stored track visibility untouched and hands the view an effective one while tracks are isolated; for bars it hands
the view a scene that holds only the notes of those bars. Two existing protections and one existing refusal get tests.

## Technical Context

**Language/Version**: C++20; navigation is Qt-free, the rest is Qt 6 Widgets
**Primary Dependencies**: `roll::WheelNavigator`, `LayeredRollWidget`, `LayeredRollEditor`, `roll::Scene`, `roll::TrackLayerModel`,
`RollResizeBar`, `roll::FollowController`
**Storage**: none (view state)
**Testing**: the five `backlog.cap_0195.*` tests, Qt offscreen; the shortcut list test covers the new key row
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: desktop application
**Performance Goals**: no extra work while nothing is isolated
**Constraints**: the song changes only through the editor's submit path; no format change of the saved view
**Scale/Scope**: about 250 lines of code and 250 lines of tests

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: the navigator stays in mg_core without Qt. One song service: every edit still goes through `submit` with its lock,
  scope and revision checks; the isolation check is an additional refusal. Offline: nothing is sent.

No violation to justify.

## Project Structure

```text
include/midigenesis/pianoroll/navigation.h, src/pianoroll/navigation.cpp   continuesScroll
src/gui/pianoroll_raster.{h,cpp}   wheel event classification, keys, isolation text, full scene for proposals
src/gui/pianoroll_edit.{h,cpp}     isolation state, effective layers, shown scene, refusal outside the bars
src/gui/roll_resize_bar.{h,cpp}    the Isolate menu beside the resize buttons
src/gui/shortcut_help.cpp, docs/lab/engineering/rounds/round3/ux/{keyboard,capability-map}.md   the new keys and control
tests/gui/test_layered_roll_navigation.cpp   AC-1
tests/gui/test_layered_roll_isolation.cpp    AC-2, AC-3, AC-4 (new program)
tests/gui/test_command_palette.cpp           AC-5
```

**Structure Decision**: isolation lives in the editor because only it knows the stored layers, the song and the edit path.

## Complexity Tracking

None.
