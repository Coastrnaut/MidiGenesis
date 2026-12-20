# Contract: system contrast pairs on the piano roll (MG-1558)

## Qt-free (mg_core, `midigenesis/pianoroll/palette.h`)

- `struct SystemContrastPairs { Rgba window, windowText, highlight, highlightedText; }`
- `RenderTheme withSystemContrast(RenderTheme base, const SystemContrastPairs& pairs)`: returns `base` with
  background = rowAlt = window, text = gridBar = gridBeat = windowText, selection = highlight (alpha forced to 255);
  every other member (track colours, note style, labels, ink, ghost settings) is unchanged.

## Studio

- `LayeredRollWidget::setSystemContrast(std::optional<SystemContrastPairs>)`: kept across `setTrackPalette` calls and
  applied after the token theme; `std::nullopt` returns to the token theme.
- `StudioShell::setSystemContrast(...)` passes it to the layered roll.
- `MainWindow::setSystemContrastProbe(std::function<std::optional<SystemContrastPairs>()>)`: test seam. The window
  uses the pairs only when the system high-contrast flag is on and the choice is System or High contrast.

## Acceptance test

`backlog.cap_0192.ac03_roll_uses_system_contrast_palette` = `mg_studio_tests test_theme_tokens systemContrastPairs`.
