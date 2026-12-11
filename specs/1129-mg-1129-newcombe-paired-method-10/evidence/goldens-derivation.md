# MG-1129 goldens: derivation

Computed 2026-12-10 by a stand-alone scratch script (session scratchpad, `python -I`, no repository import; not
committed, per the CLAUDE.md Python rule). Method:

- Counts, the proportions p1 = (a + b)/n and p2 = (a + c)/n, the phi numerator and the margin product
  (a+b)(c+d)(a+c)(b+d) are exact rationals (`fractions.Fraction`).
- Method 8 numerator ad - bc; method 10: max(ad - bc - n/2, 0) when ad > bc, else ad - bc (Newcombe 1998, Stat Med
  17:2635-2650, p. 2639, as quoted in research b11 and rulings 36).
- Wilson limits by the closed form (2k + z^2 -/+ z sqrt(z^2 + 4k(n-k)/n)) / (2(n + z^2)), exact 0 at k = 0 and 1 at
  k = n; every square root (Wilson, margin product, delta, epsilon) in `decimal` with 60 significant digits.
- z = 1.959963984540054 (95%) and 1.644853626951472 (90%).

| Table (a, b, c, d) | level | method 8 low, high | method 10 low, high | phi m8 / m10 | Table III printed m10 |
|---|---|---|---|---|---|
| 20, 12, 2, 16 | 95% | 0.0618047582, 0.3241622931 | 0.0561564248, 0.3292069954 | 0.4969 / 0.4550 | 0.0562, 0.3292 |
| 35, 14, 0, 1 | 95% | 0.1573198533, 0.4148715569 | 0.1460739059, 0.4174624742 | 0.2182 / 0.0623 | 0.1461, 0.4175 |
| 1, 98, 0, 1 | 95% | 0.9174055668, 0.9915836589 | 0.9170870180, 0.9916426092 | 0.0101 / 0 (floored) | 0.9171, 0.9916 |
| 27, 0, 0, 27 | 95% | 0, 0 | -0.0350696630, 0.0350696630 | 1 / 0.9630 | -0.0351, 0.0351 |
| 54, 0, 0, 0 | 95% | -0.0664135881, 0.0664135881 | same | 0 (margin) | -0.0664, 0.0664 |
| 0, 30, 0, 0 | 95% | 0.8394678199, 1 | same | 0 (margin) | 0.8395, 1.0 |
| 2, 97, 1, 0 | 95% | 0.8721164783, 0.9853664502 | same | -0.5715 (negative, unchanged) | 0.8721, 0.9854 |
| 34, 20, 1, 5 (T1) | 90% | 0.2074730696, 0.4199332099 | 0.2033706835, 0.4226409195 | 0.2817 / 0.2254 | (rulings 36.3: 0.203, 0.423) |

Cross-checks: all 18 Table III rows were recomputed; the method-8 formula reproduces every printed method-8 row and the
method-10 formula every printed method-10 row except the (1, 97, 1, 1) lower limit (0.873672 against a printed 0.8736,
research b11's print slip). The same script reproduces the five former oracle goldens of `newcombe_paired_score`
(now `newcombe_paired_score_m8`) to the last printed digit, and rulings 36's recomputation of (20, 12, 2, 16)
(0.056156 to 0.329207; plain 0.061805 to 0.324162).

Full 25-decimal values: tests/r6/stats/effects_reference.json `newcombe_paired.exact`; oracle values with their working
strings: tests/oracles/stats_methods/contract/goldens/newcombe_paired_score{,_m8}.json.
