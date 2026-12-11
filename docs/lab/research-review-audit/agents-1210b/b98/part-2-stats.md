# b98 part 2: independent statistics for v5 (13.R8 item 2)

Doc-only, outcome-blind, 2026-12-10 13:05-13:20 EST. Every number is arithmetic or simulation on stated assumptions; none
is a measured F16 cost or outcome. Script `b98/stats_r8.py` (`python -I stats_r8.py 2000`, standard library only,
written without importing b85r6/stats_r6.py), sha256 f477e20c5e1d3251cde8fdd019403c2dfd33a230169b5dad5c6827bb241b2409;
output `b98/stats_r8_output.txt`, sha256 917acb04b16f2025fab7b9a8a9cea1f5e5ce780eaced90a2a4ea2c8021d75dd0. Seeds:
**20261212** (grid; +1 edge cases; +2 asymmetric concordance), **20261213** (extension options), **20261214** (pilot band);
reference draws for extension truth use seed 7. Grid and edge cells 2,000 replicates (Monte Carlo SE of a coverage near
0.95 is about 0.005); extension 1,000 replicates (SE about 0.007). Labels V/R/I/U as in the main file.

## 1. Goldens: Newcombe 1998, methods 10 and 8 (V)

**Correction to the brief:** the published method 8/10 values are in **Table III** (pp. 2641-2642), not Table II; Table II
holds methods 1-7 only (V: b11:54-55). The script checks all 18 Table III rows (as transcribed in b11:90-110):

- Method 8 (plain phi): **18/18** rows match the printed four digits.
- Method 10 (phi numerator max(eh - fg - n/2, 0) when eh > fg): **17/18**; the miss is (1, 97, 1, 1), where eh < fg so
  methods 8 and 10 must coincide (0.873672); the printed 0.8736 is a print slip (b11 verdict, R-level reading of the paper).
- Six-decimal goldens for the oracle (where 8 and 10 differ): (20, 12, 2, 16) m10 0.056156 to 0.329207, m8 0.061805 to
  0.324162; (35, 14, 0, 1) m10 0.146074 to 0.417462, m8 0.157320 to 0.414872; (1, 98, 0, 1) m10 0.917087 to 0.991643;
  (27, 0, 0, 27) m10 -0.035070 to 0.035070, m8 0 to 0; margin-zero rows (54, 0, 0, 0) -0.066414 to 0.066414 and
  (0, 30, 0, 0) 0.839468 to 1; negative phi (2, 97, 1, 0) 0.872116 to 0.985366. These equal b85r6 8.1 and rulings §36
  (R) to six decimals, from independent code.
- Exact McNemar (two-sided conditional binomial, 2 x smaller tail, capped at 1) is printed per golden row; it is
  undefined-free at f + g = 0 (p = 1).

## 2. Grid n = 60/90/100/120/150, D = 0.10..0.50, Delta = 0..0.20 (I, simulation)

Model: both = neither = (1 - D)/2, GEN-only = (D + Delta)/2, P+-only = (D - Delta)/2. Full grid (115 cells) in the output
file section 2. Planning rows (method-10 mean half-width / P(L > 0) / coverage; exact McNemar P(p < 0.05)):

| D | Delta | n 60 | n 100 | n 120 | n 150 |
|---|---|---|---|---|---|
| 0.30 | 0.00 | .136 / .030 / .944; .026 | .106 / .018 / .959; .026 | .097 / .019 / .955; .036 | .087 / .019 / .956; .034 |
| 0.30 | 0.10 | .134 / .302 / .954; .219 | .105 / .448 / .945; .365 | .096 / .520 / .955; .453 | .086 / .614 / .949; .563 |
| 0.30 | 0.15 | .132 / .594 / .962; .500 | .102 / .789 / .947; .723 | .094 / .869 / .946; .834 | .084 / .942 / .953; .922 |
| 0.40 | 0.15 | .152 / .458 / .956; .355 | .119 / .667 / .958; .612 | .109 / .752 / .948; .710 | .098 / .840 / .956; .807 |
| 0.50 | 0.00 | .173 / .025 / .953; .029 | .136 / .027 / .951; .036 | .125 / .029 / .946; .039 | .112 / .024 / .952; .035 |
| 0.50 | 0.15 | .169 / .392 / .947; .308 | .133 / .591 / .946; .528 | .122 / .675 / .958; .629 | .109 / .744 / .950; .707 |
| 0.50 | 0.20 | .167 / .594 / .946; .522 | .130 / .847 / .949; .806 | .120 / .883 / .951; .863 | .107 / .938 / .948; .922 |

Findings (I):

1. Method 10 coverage is 0.936-0.971 in every symmetric cell with D >= 0.10 and Delta < D: near nominal, slightly
   conservative at small D. Method 8 is 0.002-0.006 narrower and up to 0.03 less covering at D = 0.10, n = 60 (0.939 vs
   0.967 at Delta 0). Method 10 stays primary.
2. **D = 0.50 costs about 0.03 of half-width over D = 0.30** at every n (n 100: 0.136 vs 0.106). R7's normal column
   (1.96 sqrt(D/n)) is within 0.006 of the method-10 mean half-width at Delta = 0 (V: e.g. n 100, D .5: 0.139 vs 0.136).
3. Exact McNemar is a less powerful sensitivity than "interval excludes 0" (e.g. D .3, Delta .15, n 100: 0.72 vs 0.79);
   it is a robustness row, never a substitute primary. Agreement in direction is expected; disagreement near the
   boundary is reported, not resolved.
4. 80% "power" (normal; P(L > 0) is a planning probability, not observed power): smallest Delta with 80% at D 0.30 is
   0.195 (n 60), 0.152 (n 100), 0.139 (n 120), 0.125 (n 150); at D 0.50: 0.251, 0.196, 0.180, 0.161 (output section 7).

## 3. Zero and extreme discordance (V for fixed tables, I for coverage)

- f = g = 0 (no discordant pairs): method 10 gives a non-zero interval, e.g. (50, 0, 0, 50) -0.0192 to 0.0192, (30, 0, 0,
  30) -0.0317 to 0.0317; method 8 gives the degenerate 0 to 0. Margin-zero tables (100, 0, 0, 0) and (0, 0, 0, 100) give
  -0.0370 to 0.0370 under both (phi = 0). Exact McNemar p = 1. **Rule (I):** a degenerate method-8 interval is never
  printed as "exactly 0"; the primary is method 10.
- All pairs discordant one way, (0, 60, 0, 0): 0.9149 to 1.0000; (0, 50, 50, 0): -0.1923 to 0.1923.
- **One-sided discordance (P+-only = 0, Delta = D) under-covers:** 0.926-0.942 at D = 0.10-0.20 (output section 2),
  0.881 at n = 100, D = Delta = 0.02 (section 3). At tiny D (0.01-0.05, Delta 0) coverage is 0.97-1.00 because most tables
  have f = g = 0 (up to 54% at n 60, D 0.01). These are floor/saturation regimes the pilot band (section 6) and the
  V3-3 flag already treat as "no categorical claim"; report the four cells, not only the interval.

## 4. Asymmetric concordance (I)

both = (1 - D) a, neither = (1 - D)(1 - a), n = 100, a from 0.05 to 0.95: method-10 half-width varies by at most 0.002
and coverage stays 0.936-0.960 (output section 4). The symmetric planning grid is therefore not optimistic for unequal
both-success and both-failure shares, given D. D, not a, drives precision.

## 5. Extension options under cost/outcome correlation (I)

Model (output section 5): per song a lognormal cost (CV 0.6) whose mean depends on the song's outcome (failed songs cost
x(1 + beta), successes adjusted to keep the arm mean; "opp" = P+ uses -beta, an arm-opposite cost/outcome link); a song
reaching U stops at U and fails; 2U reserved per pair; core n_G from U; extension in blocks of 10 while 300 - spent >=
20U, up to 150. Truth = the at-cap estimand from 200,000 reference pairs.

| Scenario | n_G, mean pooled n | A (core) bias / coverage / hw | B (pooled primary) bias / coverage / hw | corr(core qualified count, blocks) |
|---|---|---|---|---|
| U 1.50, means 1.00/1.30, D .4, beta 0 | 100, 140.3 | -0.003 / 0.951 / 0.124 | -0.001 / 0.943 / 0.105 | +0.23 |
| U 1.50, 1.10/1.40, D .4, beta +0.6 | 100, 149.7 | -0.001 / 0.961 / 0.122 | -0.001 / 0.954 / 0.101 | +0.31 |
| U 1.50, 1.10/1.40, beta -0.6 opp | 100, 149.9 | -0.002 / 0.953 / 0.116 | -0.003 / 0.940 / 0.095 | +0.14 (corr with d_hat -0.13) |
| U 2.50, 1.80/2.20, D .5, beta +0.6 | 60, 89.6 | -0.002 / 0.947 / 0.172 | -0.002 / 0.950 / 0.142 | +0.55 |
| U 2.50, 1.80/2.20, beta -0.6 opp | 60, 89.6 | 0.000 / 0.952 / 0.161 | +0.003 / 0.947 / 0.132 | +0.30 (corr with d_hat -0.36) |

Findings (I):

1. In all 25 scenarios option B's bias is under 0.005 and coverage 0.931-0.958 (one cell 0.931, about 2.7 SE below 0.95,
   U 1.50 opp beta -0.6; within noise or a slight dip). Extension buys about 0.02-0.04 of half-width.
2. Even when extension size correlates with the core's qualified count (up to +0.55) or its difference (up to -0.36),
   the pooled interval's coverage holds in these models, because extension pairs are fresh, independent draws and the
   stopping depends on cost, not on the paired difference directly.
3. **This is not the verification R7 asks for** (r7.md:88): the models are lognormal, independent across pairs, without
   held reservations, reruns, drift over time or provider-side stops. Recommendation stays **option A** (fixed core
   primary; extension supplementary plus pooled descriptive), with option B open only if an independent reviewer
   repeats this under the exact registered rule and F0b-4 cost distributions. Option C (no extension) is statistically
   clean and loses only the supplementary precision.
4. When mean costs are well below U (first rows in the output), every run extends to 150 and the correlation is 0:
   the extension only matters when the core spends most of its reservation.

## 6. Pilot band 2..14 of 16 (I)

P(pass) with 8 pairs, k = pooled qualified songs (output section 6):

| Per-arm rate (both arms) | 0.02 | 0.05 | 0.10 | 0.20 | 0.50 | 0.80 | 0.90 | 0.95 | 0.98 |
|---|---|---|---|---|---|---|---|---|---|
| P(2 <= k <= 14) | 0.04 | 0.18 | 0.49 | 0.85 | 1.00 | 0.86 | 0.46 | 0.18 | 0.04 |

- **Direction-neutral (V by construction, I by simulation):** swapping the arm rates leaves P(pass) unchanged within
  Monte Carlo error (e.g. 0.30/0.05: 0.818 vs 0.814; 0.95/0.70: 0.808 vs 0.819). It uses the pooled count only.
- **Useful as a saturation screen, weak as a guarantee:** it stops a study whose pooled rate is <= 0.02 or >= 0.98 with
  probability about 0.96, but passes a pooled rate of 0.10 or 0.90 about half the time, where the main study would sit
  at D <= 0.2 near a floor or ceiling. It says nothing about the effect or power. Accept as V4-1, pre-specified, with the
  V3-3 floor/saturation flag on the main block kept as the second guard (R7 §4 agrees).

## 7. The decision-relevant margin (I)

- P(whole method-10 interval inside (-0.10, 0.10)) at Delta = 0: D 0.30: 0.000 (n 60), 0.026 (n 100), 0.074 (n 120), 0.251
  (n 150); D 0.40-0.50: at most 0.035. "Within plus or minus 0.10" is essentially unreachable at D >= 0.30 for n <= 120.
  At D 0.10 it happens 6% of the time even when the true Delta is 0.10 (n 100), so it must never be the headline.
- What the funded core can resolve (80% planning probability): about 0.15 at n 100 and D 0.30, 0.18-0.20 at D 0.40-0.50.
  **A decision-relevant margin of 0.15-0.20** (an extra one or two qualified songs in ten) is what the design can show;
  0.10 stays a discussion threshold (V3-1). An interval crossing 0 with a point estimate of 0.15-0.20 is still
  decision-useful information (R7 §4), reported in numbers first.
- Sizing (V): 80% at Delta 0.10 needs n 234 (D .3) to 391 (D .5); at Delta 0.15, 103-173; at 0.20, 57-96. 150 pairs is the
  ceiling, so Delta 0.10 is out of reach at any funded n.
