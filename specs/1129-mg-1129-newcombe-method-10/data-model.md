# Data model: MG-1129

- **Paired table**: a, b, c, d integers >= 0 (command bound 10000 each and in total); n = a + b + c + d.
- **Paired effect row** (both methods, same keys and order as today): effect `paired_risk_difference`, estimate
  (b - c)/n, interval [max(-1, lo), min(1, hi)], level, method (`newcombe_paired_score` | `newcombe_paired_score_m10`),
  n_units n, n_clusters n, zeros 0, phi, discordant b + c; n = 0: NaN estimate and limits, reason "no pairs".
- **newcombe_method option**: 8 (default) | 10; anything else refused.
- **Oracle golden case**: {name, args {a, b, c, d}, expect {diff, low, high, phi}, tol, working, published_anchor}.
