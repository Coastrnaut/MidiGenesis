# Data model: MG-1083j

| Method id | Arguments | Result fields (tolerance) | Refusals |
|---|---|---|---|
| spearman | x, y (numbers, equal length >= 2) | rho (rel:1e-12), n (exact); null rho + reason when a side is constant | missing, length mismatch, fewer than 2 pairs |
| mann_whitney_auc | high, low (numbers) | auc (rel:1e-12), n_high, n_low (exact); null when a group is empty | missing, not numbers |
| cliffs_delta | high, low | delta (rel:1e-12), n_high, n_low; null when a group is empty | as AUC |
| cluster_mean_t | clusters (non-empty number lists), mu (default 0) | t, mean, sd (rel:1e-12), df, clusters (exact), p_two_sided, p_greater, p_less (rel:1e-10); null t/p + reason at k < 2 or sd = 0 | empty cluster list, empty cluster |
| cohen_kappa | rater1, rater2 (strings, equal length >= 1) | kappa, po, pe (rel:1e-12), n (exact); null kappa when pe = 1 | length mismatch, empty, not strings |
| mcnemar_odds_ratio | b, c (counts), level (0.95) | estimate, low, high (rel:1e-12); null where infinite or undefined | negative, non-integer |
| newcombe_unpaired_score | k1, n1, k2, n2 (counts), level | estimate, low, high (rel:1e-12); null when an arm is empty | k > n, negative |
| design_effect | cluster_size (>= 1), icc (default 0.3) | value (rel:1e-12) | cluster_size < 1, icc outside [-1, 1] |
| effective_n | units (>= 0), cluster_size (default 1), icc (default 0.3) | value (rel:1e-12) | as design_effect, negative units |

Parity row: as MG-1048 (group, method, name, args, fields{field: {path, tol}}). Divergence: as MG-1048 divergences.json.
Coverage row: function, tests, parity method, note.
