# Research: MG-2417

- Decision: show the existing `TargetDistribution` read-only. Rationale: the data exists (calibration.h:39); showing it
  changes no value. Alternative: a separate `metrics.calibration` tool — rejected (the band is read in evaluate.metrics).
- Decision: refuse the flag without a style. Rationale: the distribution is per style; silently ignoring would hide a
  wrong request.
- Decision: digest sorted by label. Rationale: labels are unique within a screen (MG-669), so sorting gives an
  order-free identity; including provenance and version ties the threshold to the exact references.
- Decision: genre-neutral test through the public catalogue and `evaluate.metrics`. Rationale: those are what readers
  see; a check on the static table alone would be trivial.
