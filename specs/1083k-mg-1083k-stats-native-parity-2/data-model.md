# Data model: MG-1083k

| Method id | Arguments | Result fields (tolerance) | Refusals |
|---|---|---|---|
| permutation_test_exact | diffs (numbers) | p_two_sided (exact), n (exact), nonzero (exact), mean (rel:1e-12) | missing diffs, not numbers, more than 20 non-zero, empty |
| power_mcnemar | n (count >= 1), p_b, p_c (in [0, 1], sum <= 1), alpha (0.05), alternative (greater) | power (rel:1e-12), n (exact) | n < 1, p outside [0, 1], p_b + p_c > 1, alpha outside (0, 1), bad alternative |
| known_groups_estimate | songs: list of [high, low] number lists | auc, cliffs_delta (rel:1e-12), n_units, n_high, n_low (exact); null estimates + reason with an empty pooled group | empty songs, a song not a pair, not numbers |
| wilson_halfwidth | n (>= 1), p ([0, 1]), z (1.959963984540054) | value (rel:1e-12) | n < 1, p outside, z <= 0 |
| newcombe_halfwidth | n1, n2 (>= 1), p1, p2 ([0, 1]), z | value (rel:1e-12) | as Wilson |
| spearman_halfwidth | n (>= 1), rho ([-1, 1]), level (0.95) | value (rel:1e-12); null + reason at n <= 3 or abs(rho) = 1 | n < 1, rho outside, level outside (0, 1) |

Parity row, divergence and coverage row: as MG-1083j.
