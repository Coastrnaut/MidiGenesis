# Research: MG-1230

## R1 Tie-break by dominance versus augmented Chebyshev

- Decision: a dominance-respecting pass over groups of exactly equal Chebyshev scores.
- Rationale: an augmented score `max_k w_k(1-v_k) + rho * sum_k w_k(1-v_k)` (Steuer and Choo 1983 style) also removes
  weakly dominated winners, but it changes every score and can reorder non-dominated candidates (AC-3 planted failure:
  C=(0.7,0.5), D=(0.5,0.9) flips to D first). The pass changes nothing unless a dominance pair is tied.
- Alternatives: augmentation with tiny rho (still reorders exact non-dominated ties, and changes printed scores);
  inserting dominance into the sort comparator (dominance is a partial order, so the comparator would not be a strict
  weak ordering; undefined behaviour in std::sort).

## R2 Can a dominator have a different score?

- Decision: only ties need handling.
- Rationale: if A dominates B on resolved values, every term w_k(1-a_k) <= w_k(1-b_k), so score(A) <= score(B). When the
  scores differ A is already ahead. Under the exclude policy a candidate lacking a value is incomparable (MG-274
  `objectiveDominates`), so the pass never compares across different resolved sets.

## R3 Sweep consequences

- Decision: no change to the sweep aggregation (wins desc, mean rank asc, id).
- Rationale: with the per-vector order fixed, a dominated B is never first while A is present (0 wins) and is behind A in
  every vector (strictly higher mean rank), so the aggregate puts A ahead automatically.
