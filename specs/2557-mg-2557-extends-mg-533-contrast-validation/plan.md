# Implementation Plan: MG-2557 Extends MG-533 Contrast validation

**Branch**: `feat/r7-g114-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2557-mg-2557-extends-mg-533-contrast-validation/spec.md`

## Summary

MG-533 audits colour roles; this feature measures what the studio actually draws. A small Qt-free measure over a pixel
grid (most frequent face, highest-contrast glyph colour, the indicator pixels between two renders, a full-width
indicator row inside the current tab) is added next to MG-2787's canvas measure. One new Qt test,
`tests/gui/test_drawn_contrast.cpp`, renders every workspace page (AC-1), focus and selection states with a capture
report (AC-2), every tab bar (AC-3) and the AI composer dock with the Approvals and the Brief tab current (AC-4, AC-5),
in three themes; each slot has a planted variant that MG-533's palette audit misses. Any product fault the scans find is
fixed in presentation code only (`src/gui/theme_palette.cpp` or the widget that paints it).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: Qt 6 Widgets and QtTest for the GUI test; the measure itself is Qt-free in `mg_core`
**Storage**: N/A (the capture report is a temporary file)
**Testing**: CTest; `mg_studio_tests test_drawn_contrast <slot>` on the offscreen platform, registered as `backlog.r8_284.ac01..ac05` and `_planted`
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: desktop application
**Performance Goals**: each registered test under its 600 s timeout
**Constraints**: offscreen platform, no process start, no network, no song or project change
**Scale/Scope**: about 10 workspace pages x 3 themes; every tab bar of the window; 4 focus controls and 1 list per theme

## Constitution Check

- I Native toolchains: CMake presets, C++ only; no new language. Pass.
- II Qt-free core: the measure (`include/midigenesis/pianoroll/drawn_contrast.h`) uses only the existing `Rgba` and `contrastRatio`; `mg_core` gains no Qt dependency. Pass.
- V Proportionate verification: one test program, a planted variant per AC. Pass.
- VI Honest claims: design targets only, no WCAG conformance wording; disabled text exempt as in MG-533. Pass.
- VII Privacy: nothing leaves the machine; the report holds colours and widget names only. Pass.
- Studio 2.0: presentation only; stored projects replay unchanged. Pass.

Re-check after design: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2557-mg-2557-extends-mg-533-contrast-validation/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/drawn-contrast.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/pianoroll/drawn_contrast.h   # Qt-free measure (new)
src/pianoroll/drawn_contrast.cpp                 # (new)
tests/gui/test_drawn_contrast.cpp                # Qt test, slots per AC and planted (new)
tests/qt/CMakeLists.txt                          # backlog.r8_284.* registration (shared, one block)
src/gui/marked_tabs.h/.cpp, src/gui/focus_ring.h/.cpp (new), src/gui/studio_shell.cpp, src/gui/mainwindow.cpp  # the faults the scans found
```

**Structure Decision**: single project; the measure sits beside MG-2787's `canvas_contrast` in the piano-roll
library because it shares `Rgba` and `contrastRatio`.

## Complexity Tracking

None.
