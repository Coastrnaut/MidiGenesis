# Data model: MG-3743

- PresetResolution (existing) gains: `unmatchedGenre` (string, empty unless fallback and a listed word occurs),
  `suggestions` (catalogued preset ids, list order), `otherUnmatched` (later listed words, first-appearance order).
- AdherenceItem (existing) gains `reason` (string, empty for every item except the unmatched genre item).
- GenreProfile: two entries appended (ids `industrial_metal`, `metal`); see research.md R1.
- WeightProfile: two preset profiles with basis `derived:rock`.
