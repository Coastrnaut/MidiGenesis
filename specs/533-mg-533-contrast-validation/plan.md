# Implementation Plan: MG-533 Contrast validation

**Branch**: worktree branch (spec dir `533-mg-533-contrast-validation`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

1. **Token palette for the studio** (GUI layer): new `src/gui/theme_palette.h/.cpp`:
   - `QPalette tokenPalette(const QString& theme)`: parses the embedded token file (`roll::TrackPalette::embeddedTokens()`,
     `mg::Json::parse`; read-only use of the piano-roll module) and maps tokens to roles following tokens.json `qt`:
     Window, WindowText, Base, AlternateBase, Text, Button, ButtonText, PlaceholderText, ToolTipBase, ToolTipText,
     Link, LinkVisited, BrightText, Mid/Dark/Shadow/Light (= `border`), with the documented difference Highlight =
     `focus`, HighlightedText = `textOnAccent` (focus outline of the custom canvases). Disabled group text roles =
     `textDisabled`. Unknown theme names fall back to light.
   - `struct ContrastRow { QString theme, foreground, background, kind; double ratio, target; bool pass; }` and
     `QList<ContrastRow> contrastAudit(const QPalette&, const QString& theme)` over the palette actually set on a
     widget, plus the canvas rows from `roll::TrackPalette::themeColor` (text/canvas, text/canvasAlt 4.5; gridBar/canvas,
     focus/canvas 3.0) and the exempt rows (disabled text) with `target = 0`.
   - `QString contrastAuditMarkdown(const QList<ContrastRow>&)`: the table rendered exactly as in the document.
2. **MainWindow::applyTheme** uses `tokenPalette(name)` instead of the Fusion palette plus hand-set roles (the high-contrast
   theme keeps a black base, as MG-119's test asserts).
3. **Tests**: `tests/gui/test_contrast_audit.cpp` (RUN_SERIAL: studio window): for each theme apply it to a window and
   audit `w.palette()`: 0 non-exempt failures; the document table between `<!-- contrast-audit:begin -->` and
   `<!-- contrast-audit:end -->` equals `contrastAuditMarkdown` for the three themes; the document contains the
   exceptions section and no conformance claim; a planted failing palette (light text on white) is reported (negative).
   Red phase: run the audit against the pre-change palette (Fusion light + hand-set dark) and record its failures.
4. **Docs**: `docs/round3/ux/contrast-audit.md`; research note; S692 (Understanding 1.4.3) new; S389 (1.4.11) and
   S343/S395 (contrast themes) reused.

## Technical Context

C++20 /W4 /WX, Qt 6 Widgets/Test. No core change (WCAG ratio math reused from `roll::contrastRatio`). No network.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: no core change. |
| V Test-first | Planned: red-phase audit of the current palettes before the change. |
| VI Honest claims | Pass: design targets only; forbidden-claim scan. |
| VII Provenance | Pass: S692, S389. |

Post-design re-check: pass.
