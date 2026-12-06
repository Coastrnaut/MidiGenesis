# Research: Diversity-preserving candidate selection (MG-764)

## R1 Admission rule
- Decision: maximal marginal relevance (Carbonell and Goldstein 1998, doi:10.1145/290941.291025) with lambda 0.7 plus
  a hard similarity threshold 0.6, applied tier by tier of satisfied hard checks.
- Rationale: MMR balances quality and novelty; the tiering keeps hard constraints first (no trade), the threshold makes
  "near-identical" testable. MG-506 variant ranking already uses MMR in the GUI.
- Alternatives: MAP-Elites grid (Mouret and Clune 2015, doi:10.48550/arXiv.1504.04909) needs behaviour descriptors and
  many more candidates than the loop produces; novelty search with local competition (Lehman and Stanley 2011,
  doi:10.1162/EVCO_a_00025) needs a population. Both inform the "one elite per niche" reading of the threshold.

## R2 Musical distance
- Decision: Jaccard similarity of the MG-687 all-voices transposition-invariant fingerprints (`compareFingerprints`).
- Rationale: the one detector library (R6-019); a transposed copy is recognised as identical. RMS distance in objective
  space was rejected: two different songs can have identical metric values, and identical songs differ only in a
  revision string.

## R3 Exploit guard
- Decision: exact recurrence (MG-671) ceiling; unknown recurrence with a ceiling set is rejected; the loop's own
  guard flag is honoured.
- Rationale: verbatim looping is what raises exact recurrence; R6-010 unknown policy forbids imputing.

## R4 Feasible-first order
- Decision: the loop's MG-761 objective (lexicographic feasibility then R6-010 `chebyshevScore`).
- Rationale: clarification Q4: reuse the R6-010 ranker interface, add only the admission step.
