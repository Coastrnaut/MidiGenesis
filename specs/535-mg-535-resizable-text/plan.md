# Implementation Plan: MG-535 Resizable text

**Branch**: worktree branch (spec dir `535-mg-535-resizable-text`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Coordination**: the MG-526/531..534 agent owns the arrangement timeline, noncolour cues, contrast and DPI files.
This feature adds new files and small hooks in `mainwindow.{h,cpp}` (View menu entry, controller, status bar
mirror) and `panels.cpp` (wizard prompt name and minimum lines, estimate wrap). No DPI or scale-factor code is touched.

## Summary

1. **`src/gui/text_scale.{h,cpp}`** (new, GUI layer):
   - `kMinTextScale` 100, `kMaxTextScale` 225, `kTextScaleFollowSystem` 0; `clampTextScale(int)`.
   - `systemTextScalePercent()`: Windows per-user `HKCU\Software\Microsoft\Accessibility\TextScaleFactor` through
     QSettings NativeFormat (read only), 100 when absent or out of range.
   - `TextScaleController(settingsFile)`: preference (0 or 100..225), `effectivePercent()`, `setPreference()` stores
     `ui/textScale` immediately and applies `QApplication::setFont(base * percent / 100)`, `load()`,
     `setSystemPercentForTest()`, `buildMenu()` (View > Text si&ze: "&Follow Windows text size (N %)", "&1 100 %" ..
     "&6 225 %", exclusive, checkable; object names `actionTextSizeFollowSystem`, `actionTextSize100`..`225`).
   - `keepMinimumLines(QPlainTextEdit*, int lines)`: minimum height = lines x line spacing + frame and document
     margins, recomputed on every font change (event filter).
   - `mirrorStatusMessage(QStatusBar*)`: the current message becomes the bar's tooltip and accessible description.
   - `clippedText(QWidget* root)`: label wider/taller than its contents rectangle, wrapped label taller than its
     height, text view with less than one visible line.
2. **MainWindow**: owns the controller (created after the base font is known, loaded before the first show), adds
   the submenu to View, `textScale()` accessor, mirrors the status bar.
3. **CompositionWizard**: prompt `objectName("wizardPrompt")`, `keepMinimumLines(prompt_, 3)`; bar estimate wraps.
4. **Docs**: keyboard.md rows for the 7 new actions (no default key, access path Alt+V, Z, ...), capability map rows,
   research note `docs/round3/research/mg-535-resizable-text.md`, source S712 (Microsoft text scaling).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets (Qt 6.5+ APIs only).
**Testing**: QtTest `test_text_scale` (starts the studio window: RUN_SERIAL).
**Constraints**: GUI only; mg_core untouched; no network; registry read only; preference is per-user settings.

## Constitution Check

- II: core untouched; no network. Pass.
- V: red phase (test written before `text_scale.h` exists) logged. Planned.
- VI: font-metric checks only; no person or screen judged legibility; stated in evidence. Pass.

## Test design

- Range and clamp with `static_assert` on the constants.
- Default follows a test system value (150 %); menu choice 200 % applies and persists into a new window; Follow
  returns to the system value.
- At 100/150/200/225 % on 1280 x 800: `clippedText(statusBar)` empty with a short notice; save badge width and
  height fit; long notice is tooltip and description; wizard: `clippedText(wizard)` empty and prompt viewport at
  least 3 line spacings.
- Planted clipped label is reported (negative).
