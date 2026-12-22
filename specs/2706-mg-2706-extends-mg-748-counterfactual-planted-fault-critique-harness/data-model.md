# Data model: MG-2706

- ExpectationRow {class, metric, direction (+1|-1|0), min_change (0.01)}; table version 1, sha256 frozen.
- MagnitudeRow {metric, direction, min_change, original (num|null), faulted (num|null), observed_change (num|null), met}.
  met = observed_change not null and |observed_change| >= min_change and (direction 0 or sign(observed) = direction).
- Overlap {a, b, metrics[]}, a < b in frozen class order.
- PairRow {class, size, status (scored|skipped), reason, magnitude[], arms{arm: {mentioned, ambiguous, ambiguous_with[],
  control_mentioned}}}.
- MatrixRow {class, metric, own_change, moves_under_own, also_moves_under[]}.
- PreservationRow {class, metric, change, preserved}; tolerance 0.05.
- MutationRow {property (tempo|key|meter), flipped[], single_property}.
- AudibilityFinding {bar (1-based), melody_track, masking_track, melody_low, melody_high, part_low, part_high, gap}.
