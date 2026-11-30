# Research: MG-285 Human evaluation study

## Exact signed-rank distribution with ties
- Decision: drop zero differences (Wilcoxon 1945, S114), mid-ranks for tied absolute differences, exact null
  distribution of W+ conditional on the observed (doubled, hence integer) ranks by dynamic programming; two-sided
  p = min(1, 2 min(P(W+ <= w), P(W+ >= w))). Normal approximation with tie correction only above 300 non-zero pairs.
- Rationale: 30 pairs is small; an exact p avoids approximation error and is reproducible.
- Alternatives: normal approximation always (rejected: inexact at n = 30); Pratt zero handling (not preregistered).

## Effect size
- Decision: matched-pairs rank-biserial r = (W+ - W-) / (W+ + W-) (simple difference formula, Kerby 2014, S116).
- Bootstrap: percentile interval over resampled pairs (Efron 1979, S115), 10 000 resamples, seed 20261130
  (preregistered), quantiles by Hyndman-Fan definition 7 (S110). A resample with no non-zero difference gives r = 0
  and is counted.

## Multiple comparisons
- Decision: Holm step-down as written in preregistration v1; family = 12 primary cells; not-run cells p = 1;
  adjusted p = running maximum of min(1, (m - i + 1) p(i)). Holm (1979) has no verifiable register record here; the
  procedure is stated explicitly, no claim is attributed.

## Rater combination
- Decision: mean of all locked raters per stimulus; median as sensitivity. Recorded in draft preregistration v2.
- Alternatives: mixed-effects model (rejected: not preregistered, needs more raters, no library); per-rater tests
  (rejected: inflates the family).

## Sample size
- Decision: Monte Carlo power under explicit planning assumptions (stimulus spread, rater noise, true shift in scale
  points, raters, pairs, Holm worst-case alpha / 12). Reported as a simulation, not data. Recommended minimum:
  8 raters x 30 pairs per comparison; the README tabulates simulated power for 4, 8, 12 raters.

## Scales
- Decision: R1/R2 verbatim from v1. Exploratory per-stimulus X1 melody, X2 groove, X3 emotional expression,
  X4 arrangement, X5 overall liking; usability U1..U5 asked once per session to raters who also used the
  application. All 7-point, original wording, no standard instrument copied.

## Sources
- Existing: S037/S038 (listening test conventions), S034, S040 (reliability, MG-287), S087 (preregistration).
- Added: S114 Wilcoxon 1945, S115 Efron 1979, S116 Kerby 2014 (Crossref bibliographic records, 2026-11-30).
