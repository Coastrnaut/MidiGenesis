# Implementation Plan: Work state kept across a panel switch (MG-2573)

**Branch**: `feat/g-studio-window-4` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A window test sets a playing loop, selected notes, a selected track and unapplied values in panels, then switches tab,
page and panel place in turn and compares everything after each switch. Any gap it finds is fixed where the switch
loses the value.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets | **Storage**: none added
**Testing**: `mg_studio_tests test_panels_tab switchingKeepsLoopSelectionAndUnsavedValues` -> `backlog.r8_300.ac01` (offscreen, no
audio device)
**Constraints**: no assertion on time or ticks: while playing only "playing" and "inside the loop" are checked

## Constitution Check

- Single workspace service: no write. PASS
- Qt-free core: not touched. PASS

## Project Structure

```text
tests/gui/test_panels_tab.cpp, tests/qt/CMakeLists.txt
src/gui/                            # only where the test finds a lost value
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md).
Post-design constitution check: PASS.
