# Implementation Plan: An old screen-reader item never names another note

**Branch**: `feat/b1000-studio-edit-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One more slot in the piano-roll accessibility test. It stores the identity of every item, changes the view and looks up each
identity again through the accessibility interface, as a screen reader does.

## Technical Context

**Language/Version**: C++20, Qt 6 (QtTest, QAccessible)
**Primary Dependencies**: `src/gui/pianoroll_accessible.cpp` (read only), the test's existing `Rig`
**Storage**: N/A
**Testing**: `backlog.mg_2890.ac01_stale_item_after_zoom` (slot `staleItemNeverNamesAnotherNote` of
`test_layered_roll_accessibility`)
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application
**Performance Goals**: N/A
**Constraints**: offscreen; no product change
**Scale/Scope**: 1 slot

## Constitution Check

*GATE: passed before research and again after design.* Tests only; nothing is contacted, no song is changed. No violation.

## Project Structure

```text
tests/gui/test_layered_roll_accessibility.cpp   slot staleItemNeverNamesAnotherNote
tests/qt/CMakeLists.txt                         CTest name
```

**Structure Decision**: in the existing test program, because it already has the song, the view and the literal names.

## Complexity Tracking

None.
