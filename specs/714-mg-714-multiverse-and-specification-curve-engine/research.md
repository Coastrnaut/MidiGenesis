# Research: MG-714 multiverse and specification-curve engine

## R1 Specification curve and multiverse
- Decision: descriptive specification curve (Simonsohn, Simmons and Nelson 2020, doi:10.1038/s41562-020-0912-z)
  over a declared multiverse (Steegen, Tuerlinckx, Gelman and Vanpaemel 2016, doi:10.1177/1745691616658637); no
  joint inference test.
- Rationale: E39 is a census (no family, no p-value); Silberzahn et al. 2018 (doi:10.1177/2515245917747646) show how
  far defensible choices move a result, which is what the label reports.
- Alternatives: Simonsohn's permutation-based joint test (rejected: would add a p-value to a descriptive entry).

## R2 Labels
- Decision: robust >= 0.9 same-sign share, fragile < 0.5, mixed otherwise (R6-125 plan text, E39 support predicate).

## R3 Sampling above 512
- Decision: stratified on the dimension with most options, seeded random.Random(20261203), preregistered kept.
- Alternatives: simple random sample (could miss whole options); first 512 in order (biased to early options).

## R4 Missing tests in the package
- Decision: add `sign_test` and `permutation_test` and a Pratt zero method to stats.py once each (they are validated
  method ids of R6-127: `sign_test`, `permutation_test`); Pratt (1959) ranks zeros with the rest and drops their ranks.
- Alternatives: a second module (rejected: one statistics package).

## R5 Drawing
- Decision: SVG text written by string formatting (fixed 4-decimal coordinates) so the drawing is byte-stable.
