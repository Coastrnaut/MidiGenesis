# Data Model: MG-1230

No new entities or fields. Existing:

- `SelectedCandidate` (ranking.h): `values` (policy-resolved, one per objective), `score`, `resolvedObjectives`, `id`,
  `sweepWins`, `sweepMeanRank`. Unchanged.
- Tie group: maximal run of candidates in the score-sorted order with both scores present and exactly equal.
- Dominance: `objectiveDominates(a.values, b.values, policy)` on the policy-resolved values (MG-274/MG-647).

Ordering rule per weight vector (Chebyshev and each sweep vector):
1. score ascending, candidates without a score last;
2. inside a tie group, repeatedly emit the first remaining member (by: more resolved objectives, then id) that no
   remaining member dominates.
