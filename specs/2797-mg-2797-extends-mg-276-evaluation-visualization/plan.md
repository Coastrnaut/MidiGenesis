# Implementation Plan: Evaluation dock plots follow the studio theme (MG-2797)

**Branch**: `feat/r7-g060-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2797-mg-2797-extends-mg-276-evaluation-visualization/spec.md`

## Summary

`EvaluationPlot::paintOn` (src/gui/evaluation.cpp, MG-276) paints a fixed white background, a fixed blue heatmap scale, a
fixed grey frame and fixed curve colours. It will read its colours from the widget's palette through one small value
type, `PlotColours`, chosen at paint time: a light palette (base lightness 128 or more) gives exactly today's constants,
with the background taken from the base colour (white for the light theme and the default palette, so the image does not
change); a dark palette gives the base colour, the border (mid) colour, the ink #96C8FF and the curve colours #FF7878 and
#6EDC8C. The new offscreen Qt test `test_evaluation_dark_theme` is registered as `backlog.r8_524.ac01`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 Widgets
**Primary Dependencies**: mg_gui (Qt), the MG-1386 token palette (`tokenPalette`, src/gui/theme_palette.h)
**Storage**: N/A
**Testing**: Qt Test offscreen (`QT_QPA_PLATFORM=offscreen`), CTest `backlog.r8_524.ac01`, existing `test_evaluation`
**Target Platform**: Windows x64 (record), Linux and macOS development
**Project Type**: desktop studio (Qt Widgets) over a Qt-free core
**Performance Goals**: no change (one palette read per paint)
**Constraints**: light theme image byte-identical; mg_core untouched (no Qt there); no metric change
**Scale/Scope**: one paint function, one header, one new test file, one CTest registration

## Constitution Check

- I. Native toolchains: MSVC/CMake only; no new tool. PASS.
- II. Offline, deterministic core: GUI-only change; core untouched; rendering is deterministic for a given palette. PASS.
- III. Modular engines: no engine change. PASS.
- IV. MIDI correctness: no MIDI change. PASS.
- V. Proportionate verification: one focused offscreen test plus the unchanged MG-276 test; planted fault (white
  background restored) must fail the new test. PASS.
- VI. Honest quality: no quality claim; contrast measured by the WCAG formula. PASS.
- VII. Provenance/privacy/licence: no data, no network. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2797-mg-2797-extends-mg-276-evaluation-visualization/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/plot-colours.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/evaluation.h            # PlotColours and EvaluationPlot::coloursFor(const QPalette&)
src/gui/evaluation.cpp          # paintOn uses coloursFor(palette())
tests/gui/test_evaluation_dark_theme.cpp   # new offscreen test (globbed into mg_studio_tests)
tests/qt/CMakeLists.txt         # add_test backlog.r8_524.ac01
```

**Structure Decision**: The change stays inside the MG-276 plot; the existing static `tensionColor()`/`energyColor()` and
`SimilarityHeatmapModel::heatColor` stay as the light constants, so the MG-276 test is unchanged.

## Complexity Tracking

None.
