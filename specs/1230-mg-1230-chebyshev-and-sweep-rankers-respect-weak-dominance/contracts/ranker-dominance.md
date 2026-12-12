# Contract: Chebyshev and sweep order with the dominance tie-break (MG-1230)

Applies to `selectCandidates` with `RankerKind::Chebyshev` and `RankerKind::Sweep` (studio `--ranker chebyshev|sweep`).

- Per weight vector: Chebyshev score ascending (absent last). Exactly equal scores form a tie group; inside it a member
  is never placed after a member it dominates (MG-274 dominance on policy-resolved values). Among members with no
  dominance relation the MG-647 order holds: more resolved objectives first, then id ascending.
- Sweep: per-vector orders as above; final order sweep wins desc, mean rank asc, id asc (unchanged).
- Guarantee: no candidate is ranked above a candidate that weakly dominates it, under Chebyshev or sweep.
- Unchanged: scores, wins and mean ranks of pools without a tied dominance pair; `mg.selection.v1` keys; Pareto and
  composite rankers; refusal codes (`ranking.bad_options`).
