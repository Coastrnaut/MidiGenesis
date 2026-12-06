# Research: Development detector (MG-680)

- Decision: query-by-motif detection over the top-voice skyline with exact integer matching per type.
  Rationale: the planted labels give the source passage; motivic transformations (transposition, augmentation,
  rhythmic variation, embellishment, fragmentation) follow textbook vocabulary already used by MG-267 (Caplin 1998,
  register S017). Alternatives: automatic pattern discovery (SIATEC-style) - out of scope, harder to calibrate; edit
  distance only (MG-267 cells) - cannot name the type or location.
- Decision: thresholds fixed in code (FR-004), calibrated by E04. Rationale: clarify Q1. Alternative: tune on the
  planted set - would make the planted test circular.
- Decision: top voice only, R6-018 top-voice rule. Rationale: clarify Q2; the planter's source is the same track.
- Decision: test oracle = MG-675 golden labels plus regeneration with the planting library. Rationale: one planting
  library in Round 6 (contract planted-labels.md); no second generator.
