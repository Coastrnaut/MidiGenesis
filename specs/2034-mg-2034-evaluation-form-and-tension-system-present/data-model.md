# Data Model: MG-2034

- SectionContrastReport: source (declared | fallback_8_bar_blocks | none), segments [{label, first_bar, bars, onsets,
  skipped}], pairs [{from, to, density, register (null), parts, contrast}], value (null when unknown), reason.
- SectionFitReport: sections [{label, strong, on, share (null when excluded), excluded}], minimum (null), tied [labels],
  reason.
- ArtifactContract: kind (mid | json | mgl | csv | txt), contract (canonical_notes | byte_identical), compares (text).
- ArtifactComparison: repeatable (bool), contract, difference (text, empty when repeatable).
- ThresholdText: text, decimals used, relation (below | at | above).
