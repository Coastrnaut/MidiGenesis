# Implementation Plan: MG-541 Accessibility gate

**Branch**: worktree branch (spec dir `541-mg-541-accessibility-gate`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

One automated gate test runs the accessibility checks in both shells (keyboard traps, Space on buttons, naming) and
the theme checks for light, dark and high contrast (colour-only cues, contrast); one application-wide Space guard
fixes the keyboard defect found in MG-539; a claims checker rejects unsupported compliance claims; a gate report lists
automated results and the owner checks as pending.

## Technical Context

C++20 /W4 /WX, Qt 6 Widgets/Test offscreen, Python 3 standard library. Qt-free cue audit (`mg::tl::cueDefects`) and the
GUI contrast audit (`contrastAudit`, `tokenPalette`) and naming scan (`namingDefects`) are reused. No core change, no
network.

## Design

1. **Space guard** `src/gui/button_space_guard.h/.cpp`: `class ButtonSpaceGuard : public QObject` installed on the
   application by `MainWindow` (one per window, reference-counted by object lifetime; idempotent). `eventFilter`: on
   `QEvent::ShortcutOverride` with `Key_Space`/`Key_Select` and no modifier, when the receiver is an enabled
   `QAbstractButton` that has focus, accept the event so the key goes to the button. `static bool wantsSpace(QObject*)`
   for tests. The MG-539 page filter is removed (single authority).
2. **Gate test** `tests/gui/test_accessibility_gate.cpp` (RUN_SERIAL), for `classic` and `studio2`:
   - window shown and active; surfaces = window + each tabified dock raised + (studio2) each workspace page shown;
   - traps: for each visible, enabled widget with Tab focus in the surface, `setFocus(Qt::TabFocusReason)`, send Tab
     KeyPress/Release (QTest) to it; focus must differ; repeat with Shift+Tab (Backtab); record traps;
   - Space: for each visible enabled focusable `QAbstractButton`, focus it, send a `ShortcutOverride` Space event; it
     must be accepted; with focus on a non-button (the window), Space ShortcutOverride is not accepted and
     `actionPlay` fires on Space (logical transport, no device);
   - naming: `namingDefects` on each surface; critical = any defect not in the MG-529 exclusion list (shared via the
     same fragments, copied as a small table with owner);
   - themes (no window needed): for light/dark/high-contrast `cueDefects(cueCatalog(builtin, theme))` empty and
     `contrastAudit(tokenPalette(theme), theme)` all pass;
   - prints a summary line per shell for the report.
3. **Claims checker** `scripts/accessibility_claims_check.py`: scans docs/**/*.md (excluding docs/archive and
   fixtures), README.md, specs/52[7-9]*, 53*, 54[01]* and `tr("...")` strings in src/gui/*.cpp; claim patterns shared
   with MG-540 (imported from `accessibility_review_check.py` by path); negated sentences and `## Forbidden claims` /
   `## Forbidden wording` sections exempt; `--self-test`. CTest `governance.accessibility_claims(_negative)`.
4. **Gate report** `docs/round3/ux/accessibility-gate.md`: table per check and shell (result, evidence class
   automated, test), advisory findings, owner-available checks pending (MG-540 NR1..NR5, HC1..HC3; MG-315 A3..A6, A8),
   limitations; MG-540 limitation L1 resolved (Space guard). keyboard.md conventions note.

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Red phase: gate test before the guard (Space findings expected). |
| VI Honest claims | Pass: automated only; owner checks pending; claims checker. |
| II Qt-free core | Pass: reuses Qt-free cue audit; no core change. |

Post-design re-check: pass.

## Project Structure

```text
src/gui/button_space_guard.{h,cpp}; src/gui/mainwindow.cpp; src/gui/simple_compose_page.{h,cpp}
tests/gui/test_accessibility_gate.cpp; tests/CMakeLists.txt
scripts/accessibility_claims_check.py
docs/round3/ux/accessibility-gate.md; docs/round3/ux/keyboard.md; docs/round3/evaluation/accessibility-review.md (L1)
docs/round3/research/mg-541-accessibility-gate.md
```
