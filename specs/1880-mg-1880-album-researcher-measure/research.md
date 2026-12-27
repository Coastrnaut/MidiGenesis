# Research: MG-1880

- Decision: reuse `measureSeam` with a default (all-free) `album::PairRelation`. Rationale: it already reads the nine
  join values on the realised notes (MG-759); free bands give values without pass/fail. Alternative (new measures)
  rejected: the AC names the existing continuity metrics.
- Decision: walk the controls in the same way as `albumSequence` (same permutation order, same seeded substream and
  shuffle), so "the existing sequence permutation baseline" is the same set of orders; the code repeats the walk rather
  than changing the MG-765 function (its output must stay byte-identical).
- Decision: metric value of an order = mean over its adjacent joins with a value; percentile = 100 x (lower + half of
  the other equal) / defined controls, rounded to 6 decimals like the sequence percentile; null below two controls.
  Exhaustive: the album order is one of the controls (excluded from its own ties). Sampled: controls are the shuffled
  orders only (as the sequence's `selfIncluded = false`).
- Decision: values compared after rounding to 1e-9 so that floating sums of the same joins in different order tie.
