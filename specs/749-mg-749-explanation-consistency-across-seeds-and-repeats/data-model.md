# Data model: MG-749

- **ConsistencySlice**: metric, kind (bar | track | phrase), bar (1-based), bars (>= 1), track (-1 = all), known (bool),
  value (normalised 0..1), flagged (bool).
- **MetricCounts**: metric, unchanged (>= 0), flips (0..unchanged).
- **PairComparison**: seed_a, seed_b, per_metric [MetricCounts], unchanged, flips, rate (flips / unchanged, null at 0).
- **RepeatIdentity**: identical (bool), first_difference (null | "finding <i>" | "statement_map").
- **MockStability**: label `mock`, cost_usd 0, seeds [1..5], maps_differing (0..4).
- **ConstructedCase** (fixtures.json): id, slices_a, slices_b, expected {unchanged, flips}.
