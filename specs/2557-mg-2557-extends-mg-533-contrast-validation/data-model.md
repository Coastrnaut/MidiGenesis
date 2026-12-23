# Data model: MG-2557

- **PixelGrid** (Qt-free): width, height, row-major `Rgba` pixels (opaque).
- **DrawnLabel**: face `Rgba`, text `Rgba`, ratio (unrounded), `measured` false when the grid is smaller than the inset allows.
- **IndicatorMeasure**: changed pixel count, count at or above target, median ratio of those, pass (count at or above `min(width, height)`).
- **TabMarkMeasure**: face ratio (current face vs unselected face), best row coverage (0..1), marked (face ratio >= 3 or coverage >= 0.6).
- **Painted text row / Indicator row / Tab row**: as in the spec's Key Entities; printed, and indicator rows written to `contrast-capture-report.txt`.
