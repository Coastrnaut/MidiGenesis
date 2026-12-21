# Research: MG-2132

- **D1 Fill detection**: strategy id words (split on `_`) contain `fill` or `fills`. The catalog has no fill category
  (`tr_drum_fill` is category `transition`, `pc_tom_fill` and `pc_phrase_boundary_fills` are performance cells).
  Alternative: a new catalog tag (rejected: touches every strategy's metadata for one rule).
- **D2 Per-class ranking**: `analysis::rankCandidates` runs once per class on that class's inputs; ranks and fronts are
  within the class. One class gives the call of today, so one-class output is unchanged.
- **D3 Interleave**: merge sorted by (within-class rank, class order: non-drum, drum_groove, drum_fill), stable.
- **D4 Same strategy, equal values**: a candidate is skipped when a kept entry has the same strategy and an equal
  `metricValues` list (both unknown or both known and equal).
- **D5 Dead zones**: groups of at least two valid candidates with the same strategy, role, seed and fingerprint and not
  all-equal parameters; per differing parameter the min and max value. Generalises the MG-1261 flag (which compares with
  sample 0 only) without changing it.
