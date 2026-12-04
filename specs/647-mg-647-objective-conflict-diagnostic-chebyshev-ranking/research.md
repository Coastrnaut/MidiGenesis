# Research: MG-647 objective-conflict diagnostic, Chebyshev ranking and unknown policy

## R1 Rank correlation for objective conflict

- Decision: Kendall tau-b over candidates where both objectives resolve (pairwise complete under the one unknown policy).
- Rationale: rank-based and scale-free, matches the ordinal nature of Pareto comparison; tau-b corrects for ties, which are common on the 0..1 grid (target bands give many 1.0 values). Negative tau means the two objectives order the pool in opposite directions more often than the same, which is what makes a Pareto front large.
- Alternatives considered: Spearman rho (less directly tied to pairwise order, which is what dominance uses); Pearson (assumes linearity on a clamped scale); tau-a (biased by ties).

## R2 Conflict threshold

- Decision: `conflicting = tau < 0`, raw tau always reported.
- Rationale: no published threshold fits these synthetic metric scales; reporting raw tau lets E11 analyse it. Not estimable is never reported as 0.
- Alternatives considered: |tau| significance test (needs a sampling model the pool does not have); a fixed -0.1 cut (arbitrary).

## R3 Scalarising ranker

- Decision: weighted Chebyshev (Tchebycheff) distance to the ideal point 1 on the common scale, weights normalised to sum 1; lower better; plain (not augmented) with deterministic tie-breaks.
- Rationale: unlike a weighted sum it can select points in non-convex regions of the front; standard in multiobjective decision making (Miettinen 1999, Nonlinear Multiobjective Optimization; Zhang and Li 2007 MOEA/D).
- Alternatives considered: augmented Chebyshev (adds a rho-weighted sum; extra parameter with no evidence for a value); weighted sum (already provided as composite).

## R4 Weight sweep

- Decision: simplex-lattice grid (Das and Dennis 1998 style) with `steps` divisions, C(steps + m - 1, m - 1) vectors; order by wins then mean rank.
- Rationale: deterministic, evenly spaced coverage of preference space; win counts say how robust a selection is to weights.
- Alternatives considered: random Dirichlet weights (needs a seed, less reproducible); only corner vectors (misses compromises).

## R5 Unknown policy

- Decision: one function maps a candidate objective value to the value every ranker sees; default exclude-and-count (existing name `incomparable`), legacy `pessimistic` opt-in applied by every ranker.
- Rationale: Clarification Q1; removes today's split where Pareto-pessimistic ranked unknowns lowest while the composite score skipped them.
- Alternatives considered: impute 0 (forbidden by Q1 and MG-274); mean imputation (fabricates values); removing pessimistic (breaks the MCP `evolve.rank` option).

## R6 Report compatibility

- Decision: add the diagnostic as an additive key to `rankingJson` and add `selectionJson` (`mg.selection.v1`) that always carries it.
- Rationale: `rankingJson` is emitted by no MCP or CLI response (tests only), so the MCP goldens and the oracle are unaffected; every report then carries the diagnostic. The selection report is what R6-011 `studio lab rank` will print.
