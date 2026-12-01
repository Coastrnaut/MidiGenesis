# MG-533 Contrast validation - evidence

Worktree agent run, 2026-12-01, on branch commit 34fe5d0a plus the MG-526..534 working tree. Release build and the
Qt-free core preset; no Debug build.

Baseline: `MainWindow::applyTheme` used the Fusion default palette for the light theme. The dark and high-contrast
themes set only window, text, button and highlight roles; the code is recorded in
`specs/533-mg-533-contrast-validation/research.md`.

Files:
- `red-phase.log`: the live audit of the old themes found 12 pairs below target (light theme figures are unblended; the
  current audit blends translucent text over its background):
  - light: highlighted text 3.69:1; visited links 3.14:1; borders 2.30:1 and 2.65:1
  - dark: text on alternate rows 1.07:1; placeholder text 1.26:1; links 1.94:1 and 1.78:1
  - high contrast: alternate rows 1.00:1; placeholder text 1.00:1; links 2.44:1 twice
- `test_contrast_audit.txt`: 6/6 after the change.
  - 60 rows over 3 themes, 0 below target.
  - `docs/round3/ux/contrast-audit.md` equals the live table, lists the exceptions and has no conformance wording.
  - A planted light-grey placeholder is reported.
  - The token palette resolves every role.
- `ctest-release-targeted.log`: 59/59. Includes `test_studio` (high contrast keeps a black base), `test_focus_traversal` (focus outline in the highlight colour) and `test_accessible_naming`.
- `ctest-governance-docs-ux.log`: 74/74.
- `build-release.log`, `core-build-debug.log`, `ctest-core-debug.log`: builds clean; core 303/303.

Changes:
- `src/gui/theme_palette.h/.cpp`:
  - The token palette follows the token file's Qt role table, with one documented difference: highlight = `focus`, highlighted text = `textOnAccent`.
  - The audit blends translucent foregrounds over their background.
- `MainWindow::applyTheme` uses the token palette.
- The MG-308 research note's baseline rows C01-C07 and C13 now cite the recorded baseline code, because that code no longer exists in `mainwindow.cpp`. The note says so.

Sources: S692 (Understanding SC 1.4.3, new); S389 (SC 1.4.11) and S395 (Windows contrast themes) also inform.

Limitations:
- Design targets only, and no claim of WCAG conformance.
- Palette roles are audited, not every pixel the Fusion style draws.
- Native dialogs and Windows contrast themes are documented exceptions.
- No Accessibility Insights run (owner-pending).
