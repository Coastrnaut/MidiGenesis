# Research: MG-1083k

## R1 Order and scope
- Decision: the MG-1083j remaining list in its estimate order: permutation exact part (1.5 h), power_mcnemar (1 h),
  known_groups estimate (1 h), sizing half-widths (2-3 h).
- Alternatives: TOST family (rejected: definitions need a spec decision), kendall_row (research "no oracle"),
  rank-biserial/two-sample HL (no product command), metric-structure analyses (4-6 h, no primary claim).

## R2 Permutation test, exact part
- Decision: sign-flip enumeration over the m non-zero differences (Fisher 1935 §21; Good 2005, Permutation,
  Parametric and Bootstrap Tests of Hypotheses, ch. 3); statistic the signed sum (equivalent ordering to the mean);
  two-sided p = #{|S*| >= |S_obs| - eps} / 2^m, eps = 1e-9 sum |d|. Zeros contribute nothing (2^(n-m) factor cancels).
  n and mean over all differences (zeros included), as the product's test_result shows.
- Product boundary observed by running the command: exact for at most 16 non-zero differences (`exact: true`);
  contract text (specs/899 Edge Cases) states sampling above 16. Oracle refuses above 20.
- Tolerance: `exact` for p (a count over a power of two is exact in double), `exact` for n, `rel:1e-12` for mean.
- Rationale for eps: inputs are decimals; floating sums that tie in exact arithmetic (the MG-721 exact_branch case has
  0.5 + 1.2 = 1.7) must count as ties; 1e-9 relative is far above summation error (~1e-15) and far below any real gap
  of decimal data.

## R3 McNemar power
- Decision: exact enumeration of the trinomial (Miettinen 1968, Biometrics 24:339-352; Agresti 2013 §11.1):
  power = sum_{B + C <= n} P(B, C) 1[p_exact(B, C, alternative) <= alpha], with P computed through log-gamma-free
  recurrences in double (binomial coefficients by products) and p_exact from the oracle's `exactMcnemar`.
- Default alternative `greater`, alpha 0.05. Refusals: n < 1, p_b or p_c outside [0, 1], p_b + p_c > 1, alpha outside
  (0, 1), alternative text.
- Tolerance: `rel:1e-12` for power (a finite sum of at most ~2 million products); `exact` for n.

## R4 Known groups estimate
- Decision: pool every song's high values and low values (a song with one empty side still contributes); AUC and
  Cliff's delta by the MG-1083j pair count; null with an empty pooled group. Fields auc, cliffs_delta, n_units.
- Product paths: `known_groups/auc/estimate`, `known_groups/cliffs_delta/estimate`, `known_groups/auc/n_units`.
- Tolerance: `rel:1e-12`, `exact` for n_units.

## R5 Sizing half-widths
- Wilson 1927: halfwidth = z sqrt(p (1 - p) n + z^2/4) / (n + z^2) (half the score interval width at the planned p).
- Newcombe 1998 method 10 (unpaired): Wilson limits of each arm at its planned p_i and n_i (the score-interval formula
  with p_i in place of k/n), L = d - sqrt((p1 - l1)^2 + (u2 - p2)^2), U = d + sqrt((u1 - p1)^2 + (p2 - l2)^2),
  halfwidth (U - L) / 2; z default 1.959963984540054.
- Spearman: Fisher z with the Bonett and Wright 2000 (Psychometrika 65:23-28) standard error
  sqrt((1 + rho^2/2)/(n - 3)); halfwidth (tanh(z_r + z se) - tanh(z_r - z se)) / 2, z from the level (0.95 exact
  constant, else the oracle's Phi^-1). Null with a reason at n <= 3 or |rho| = 1.
- Tolerance: `rel:1e-12` (closed forms).
- Refusals: n < 1, p outside [0, 1], rho outside [-1, 1], z <= 0, level outside (0, 1).

## R6 Parity placement
- paired group: MG-721 `permutation_test/exact_branch` plus synthetic exact-branch entries (ties, all zeros, 16
  non-zero, a negative-dominated case); rows `test_result/p_two_sided`, `test_result/n`, `test_result/mean`.
- power group: McNemar designs of test_stats_parity (p_b = p_c = 0; two-sided; less with alpha 0.1) plus a greater
  default case; the half-width designs of test_stats_parity plus edge cases (wilson p = 0.5 at n = 1; spearman n = 4;
  newcombe z omitted); rows `row/power` or `row/value`.
- association group: known-groups songs inputs (the test_stats_parity `auc-songs`, `cliff-songs-empty` and a song with
  an empty side).
- Planted values: `paired` permutation p, `power` McNemar power, `power` a half-width, `association` known-groups AUC.

## R7 Independence reading list
- Read: MG-721 `permutation_test.json` (args and values); contracts specs/899, 901, 903 (text); the product's result
  JSON from running `studio stats`; test_stats_parity.py builders and case lists (which stats.py function backs each
  block; designs used).
- Not read: stats.py bodies, src/analysis bodies.
