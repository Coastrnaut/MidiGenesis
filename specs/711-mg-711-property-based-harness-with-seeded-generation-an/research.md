# Research: property-based harness (MG-711)

- Decision: integrated greedy shrinking on the score (delta-debugging passes in fixed order). Rationale: Hypothesis-style
  integrated shrinking keeps every shrunk case valid by construction of the score edits; QuickCheck's type-directed
  shrinkers need a value grammar the score does not have. Alternatives: shrinking the random choice sequence (needs a
  choice-recording generator; larger change).
- Decision: splitmix64 case seeds over (seed, index). Rationale: cases independent of order; replay of one case from
  its seed. Alternatives: one stream for the whole run (a case depends on the previous ones).
- Decision: rule of three (3/n) as the detectable rate bound when no violation is found. Rationale: 95% upper bound of
  a binomial proportion with 0 events; simple and standard.
- Decision: counterexample MGL through the existing decompiler. Rationale: one MGL writer; warnings recorded.
- Basis: Claessen & Hughes 2000, doi:10.1145/351240.351266; MacIver et al. 2019, doi:10.21105/joss.01891.
