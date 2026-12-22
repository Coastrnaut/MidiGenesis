# Data Model: MG-3373

- **Pair**: id (non-empty, unique); a and b (finite numbers, or null for unavailable).
- **ComparisonVerdict**:
  - status: `supported`, `not_supported`, `no_observed_change` or `undefined`;
  - reason: `no_pairs`, `no_comparable_pairs`, `all_differences_zero`, `above_threshold`, `threshold_unreachable`, or null
    when `supported` (or `direction_unclear` when `supported` and the median changed difference is exactly 0);
  - direction: `a_higher`, `b_higher` or null;
  - counts: pairs (rows), comparable, tied, effective (comparable minus tied), missing;
  - excluded: [{id, reason}], where reason is `missing`, `a_unavailable`, `b_unavailable`, `both_unavailable`,
    `applicability_lost` or `applicability_gained`;
  - applicability: {lost, gained} in before/after mode;
  - expected: `given` or `not_given`;
  - test: the signed-rank result or null; estimate: the Hodges-Lehmann estimate or null; interval: {status: undefined,
    reason: all_differences_zero} or {status: not_computed}.
- **RankAgreement**: status `defined` or `undefined`; tau_b (number or null); n; reason (`too_few`, `constant` or null).

Rules: no rows and no expected ids give `no_pairs`; expected ids with no rows give `no_comparable_pairs` with every id
`missing`. Effective is never more than comparable. `no_observed_change` needs comparable of at least 1. An excluded pair is
never counted as tied.
