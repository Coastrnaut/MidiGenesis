# Implementation Plan: MG-2558 Extends MG-534 DPI scaling

**Branch**: `feat/r7-g114-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One new Qt test, `tests/gui/test_dpi_scaling_ext.cpp`, run per display scale like MG-534's suite: (AC-1) the Studio 2.0
window with a dense 16-track song on the Edit page, MG-534's clip scan (`clipFindings`) at two font sizes; (AC-2)
MG-529's `namingDefects` on every workspace page plus an elided-name rule; (AC-3) boundary clicks between two adjacent
1/16 notes on the layered roll (`LayeredRollWidget`) and the legacy roll (`PianoRollWidget`) at 125 %, with
fractional-position mouse events at device pixel centres. The legacy roll's hit rule (`QRectF::contains`, both edges
inclusive, first note wins) is changed to the half-open rule; the layered roll already floors and checks later items
first, which the test proves.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: Qt 6 Widgets, QtTest; existing `clip_scan.h`, `accessible_naming.h`, `pianoroll_raster.h`, `editors.h`
**Storage**: N/A
**Testing**: CTest; `mg_studio_tests test_dpi_scaling_ext <slot>` registered as backlog.r8_285.* with `QT_SCALE_FACTOR`
**Target Platform**: Windows x64 (record), Linux, macOS CI
**Project Type**: desktop application
**Performance Goals**: each test under 600 s
**Constraints**: offscreen, no process, no network, songs unchanged
**Scale/Scope**: 4 scales x 2 fonts (AC-1), 4 scales x 5 pages (AC-2), 6 device-pixel clicks per roll (AC-3)

## Constitution Check

- Qt-free core untouched (the layered roll's hit test is not changed). Pass.
- Proportionate verification: one test program, planted variant per AC. Pass.
- Honest claims: toolkit scaling stands in for monitors, as MG-534 says. Pass.
- Studio 2.0: selection only, no song change; stored projects replay unchanged. Pass.

## Project Structure

```text
specs/2558-mg-2558-extends-mg-534-dpi-scaling/  plan.md research.md data-model.md quickstart.md contracts/tests.md tasks.md
tests/gui/test_dpi_scaling_ext.cpp   (new)
tests/qt/CMakeLists.txt              (backlog.r8_285.* registration, shared block)
src/gui/editors.cpp, src/gui/editors.h  (legacy roll hit rule: half-open, documented)
src/gui/pianoroll_raster.h           (tie rule written in the class comment)
```

## Complexity Tracking

None.
