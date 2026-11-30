# Research: MG-276 Evaluation visualization

## Existing code inspected

- `formSelfSimilarityMatrix` (MG-266, transposition-normalized bar Jaccard, capped at 256 bars),
  `tonalTensionCurve` (MG-262 proxy), `textureDensityCurve` (MG-265), `computeSymbolicMetrics` (MG-273) and the
  MG-272 slicing approach (copies holding a subset of notes) are reused; nothing is re-implemented.
- Studio: `MainWindow::build()` docks (Quality, Variations, Jobs tabified); `QualityDashboard` and
  `VariationBrowser::compare` (round-1 metric difference list). `nameTableCornerButton` (MG-142) for Qt 6.8.
- `tests/gui/test_studio.cpp` accessibility smoke iterates every visible interactive widget of the main window.

## Decisions

- **Core/studio split**: all numbers and exports from mg_core so the CLI or tests can use them without Qt; the
  studio only maps them to models and pixels.
- **Energy proxy**: onset density x mean velocity, scaled to the busiest bar; documented as a proxy, not loudness
  or arousal. The existing texture density curve ignores velocity; energy needs both.
- **Heatmap colour**: linear white-to-dark-blue ramp; the same function colours table cells and plot cells so the
  rendered-pixel test is exact.
- **Lazy recompute**: per-track breakdown costs one symbolic metric pass per track, so the panel recomputes only
  while visible (marked stale otherwise) to keep the studio responsive.
- **Atomic export** with `QSaveFile`: no partial file on failure.
- Rejected: Qt Charts (extra module/licence surface, not needed); image export (not requested); recomputing in
  the GUI thread on every document change while hidden.

## Sources

- **S028 Foote 2000** (existing): self-similarity matrices visualise repetition structure. Used for the heatmap.
- **S010 Herremans and Chew 2016** (existing): visualising tonal tension over time. Used for the tension curve
  (MG-262 proxy, not their model).
- **S032 Yang and Lerch 2020** (existing): report descriptor distributions and differences rather than one score.
No new source added.
