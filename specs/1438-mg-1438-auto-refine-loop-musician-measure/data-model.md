# Data model: MG-1438

- EvaluationView: `energyScaleRaw` (double, 0 when no material), `energyScaleBar` (optional<int>, 0-based; unset when no material).
- EnergyCurve: `scaleRaw`, `scaleBar` (copied); SectionEnergy: `barsWithMaterial` (int).
- SectionInspection: `index`, `label`, `startBar`, `bars`, `target`, `measuredMean` (optional), `barsWithMaterial`,
  `rows` [{bar (0-based), measured (optional), overlap}], `scaleBar` (optional), `scaleRaw`; `text()`.
- Errors: `energy.bad_section` (index out of range).
