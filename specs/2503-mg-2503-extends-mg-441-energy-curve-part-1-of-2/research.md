# Research: MG-2503

- Decision: build on `buildEnergyCurve` (measured per bar, nullopt for no material; section targets) rather than
  `buildEvaluationView` directly. Rationale: the report reads the same values the MG-441 panel shows; bars without
  material stay unknown, never zero.
- Decision: boundary direction from the two boundary bars, thresholds +-0.05 (the MG-441 target step is 0.05).
  Alternative: section means (rejected: that is the MG-441 average the residual says is not enough).
- Decision: shape rules in a fixed order (unknown, steady < 0.10 range, build, fade, spike, dip >= 0.25, uneven).
  Rationale: simple, testable, explainable in one sentence each; conventions, not calibrated.
- Decision: arrival note = first note of `analysis::melodyNotes` with onset in the section's first bar; chord = first
  chord covering the onset; empty pitch-class list falls back to the root.
- Decision: AC-4 proxy text lives in the new report (`kEnergyProxyNote`); the MG-441 `kEnergyMeasurementNote` is kept
  byte-identical so stored output replays.
- Decision: AC-2 and AC-3 are a proposed split (AI plan themes, localized revision); not built here.
