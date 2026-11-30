# Data model: MG-223

- **FigureNote**: `degree` (int, scale-degree index), `onset` (tick >= 0), `duration` (tick >= 1), `velocity` (1..127), `locked` (bool).
- **Figure**: `notes` (sorted by onset, non-overlapping, onset + duration <= span), `span` (tick > 0). Invalid figures -> `motif.invalid`.
- **TransformInfo**: `id`, `name`, `kind` (pitch | time | structure | dynamics), `identity` (text).
- **Failure codes**: `motif.invalid`, `motif.bad_param`, `motif.locked`, `motif.inexact`, `motif.too_short`.
- Minimum note duration: 30 ticks (`kMinFigureNote`).
