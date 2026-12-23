# Data Model: MG-2413

- **DevelopmentTake**: `label` (1..64 chars, unique), `seed` (uint64, reported as given), `song` (Composition).
- **DevelopmentSeedRow**: `metric` (registry id), `values[]` (optional raw per take), `changes[]` (optional, value - first
  take's value), `range` (optional, max - min over known), `seedSensitive` (range > 1e-12 or known state differs).
- **DevelopmentSeedSensitivity**: `takes[]` (labels, seeds), `rows[5]` in registry order, `text()`.
  Errors: `development.takes.count` (< 2 or > 64), `development.takes.label` (empty, longer than 64, or duplicate).
- **NoveltySplit**: `melodic` (optional, equals development.novelty_ratio raw), `rhythmic` (optional), `windows`
  (count of later windows n-4), `text()`.
- **RefineShuffleCheck**: `originalAbove`, `refinedAbove` (optional bool), `outcome` (kept | lost | not_applicable |
  unknown), `reason`, `flagged` (outcome == lost), `text()`.

State: outcome = unknown if either above is unknown; else not_applicable if !originalAbove; else kept if refinedAbove;
else lost.
