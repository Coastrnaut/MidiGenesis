# Implementation Plan: MG-2787 Extends MG-541 Accessibility gate

**Branch**: `feat/r7-g110-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three Qt-free rules in new mg_core files, and Studio 2.0 scans on the offscreen platform that apply them:

- `mg::roll::canvasTextContrast(const DrawList&)` (include/midigenesis/pianoroll/canvas_contrast.h,
  src/pianoroll/canvas_contrast.cpp): one row per drawn text with the ink (the batch's style fill), the colour under
  its anchor (rectangles in paint order, translucent ones composited, the canvas background first) and the ratio.
- `mg::shell::readingOrderUpMoves(positions, tolerance=24)` and `mg::shell::uiaRuleFindings(elements)`
  (include/midigenesis/shell/a11y_rules.h, src/shell/a11y_rules.cpp).
- Core check tests/core_standalone/a11y_gate_ext_check.cpp: ac01 (draw lists built with makeRenderTheme in the three
  themes over a labelled multi-track scene; a planted low-contrast text), ac01-planted (the passed state: no canvas
  rows), plus rule cases for the two shell rules.
- Qt test tests/gui/test_accessibility_gate_ext.cpp (mg_studio_tests): panelReadingOrder / Planted, uiaBridgeRules /
  Planted, promptRecovery / Planted.
- Product fixes for every finding the scans report (named in tasks as found).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the scans | **Primary Dependencies**: mg_core (pianoroll, shell), mg_gui
**Storage**: none | **Testing**: CTest; mg_core_tests (Qt-free), mg_studio_tests (QT_QPA_PLATFORM=offscreen, timeout)
**Target Platform**: Windows, Linux, macOS | **Project Type**: desktop app + core library
**Constraints**: core rules Qt-free; scans offscreen, no font-width dependence (positions only compared with a 24 px
tolerance); no provider, no download; goldens unchanged unless a fix needs it | **Scale/Scope**: 4 new sources, 2 tests

## Constitution Check

- I/II Qt-free deterministic core: rules in mg_core, no Qt. Pass.
- Accessibility and honesty: automated evidence only; no Axe.Windows, Narrator or human result is claimed. Pass.
- Offline: no network; mock providers only where a page needs one. Pass.
- Verification: each acceptance with a planted passed-state variant. Pass.
Post-design: pass.

## Project Structure

```text
include/midigenesis/pianoroll/canvas_contrast.h     src/pianoroll/canvas_contrast.cpp
include/midigenesis/shell/a11y_rules.h              src/shell/a11y_rules.cpp
tests/core_standalone/a11y_gate_ext_check.cpp       registered in tests/accessibility_gate_ext.cmake (new, included from tests/CMakeLists.txt)
tests/gui/test_accessibility_gate_ext.cpp           registered in tests/qt/CMakeLists.txt (backlog.r8_514.ac02..ac04 + _planted)
tests/governance/gate_core_step/core-step-dropped-tests.tsv   rows for the two core tests
```

## Complexity Tracking

None.
