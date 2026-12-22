# Contract: evaluation plot colours (MG-2797)

- `EvaluationPlot::coloursFor(const QPalette&)` returns `PlotColours` as in data-model.md; it is pure (same palette, same
  result).
- `EvaluationPlot::render(QSize)` and `paintEvent` draw with `coloursFor(palette())`.
- With `tokenPalette("light")` or a default-constructed `QPalette`, `render` is pixel-identical to the MG-276 image (white
  background, `heatColor`, grey frame, `tensionColor()`, `energyColor()`).
- With `tokenPalette("dark")` or `tokenPalette("high-contrast")`: background pixels equal the base colour; heat(0) equals
  the base colour; heat lightness rises with similarity; tension and energy each reach contrast >= 3:1 against the base.
