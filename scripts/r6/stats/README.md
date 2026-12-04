# scripts/r6/stats (MG-666, R6-002)

Round 6 statistics package: standard library only, imported by scripts that insert `scripts/r6` into `sys.path`
(`python -I` removes the script directory). Reference semantics: `include/midigenesis/analysis/paired_stats.h`.
Parity with the C++ reference is checked by `governance.r6_stats_parity`; the C++ reference itself is checked against
published worked examples by `core.r6_stats_parity_reference` (fixtures in tests/r6/runner/fixtures/).

Method validation (unit tests against published reference values, cluster-bootstrap coverage) is R6-127's job; it
writes `validated_methods.json` in this folder (contract: specs/666-mg-666-preregistered-experiment-runner/contracts/
validated-methods.md). The R6-002 runner refuses any method not marked validated there.

## Differences to docs/lab/paper/exp/stats.py (copied, never imported)

| Function | stats.py | this package (aligned to paired_stats.h) |
|---|---|---|
| `wilcoxon_signed_rank` | exact two-sided p by integer counts for every n; returns n, zeros, w_plus, p, r | exact p by the doubled-rank distribution in doubles (same arithmetic as the C++) up to 300 non-zero pairs, tie- and continuity-corrected normal approximation above; non-finite differences ignored; returns pairs, zeros, n, w_plus, w_minus, p_two_sided, p_greater, p_less (one-sided), exact, ties, min_attainable_p; r via `rank_biserial` |
| `bootstrap_ci` | Python `random.Random(seed)`, index percentiles `stats[int(alpha/2*reps)]` | core RandomStream (xoshiro256**, splitmix64 seeding, rejection `below`), quantile7 percentiles, `level` argument |
| `holm` | list of p, returns adjusted list | cells `(id, p or None)`; None = not run, counts as p = 1; returns adjusted p and step-down rejection; ties ordered by input position |
| `median` | middle value or mean of the two middle values | quantile7 at 0.5 (identical values) |
| `mcnemar_exact` | two-sided only | adds one-sided `alternative` |
| `spearman` | as is | also nan when lengths differ |
| new | - | `RandomStream`, `quantile7`, `mean`, `rank_biserial`, `bootstrap_rank_biserial`, `spearman_bootstrap_ci` |
| unchanged | `wilson`, `kendall_tau_b` | copied |

The R6-002 runner never calls `holm`: Holm is computed once, in the evidence pack (R6-090), over each family's
preregistered members.

## Published worked examples used as references

- Wilcoxon one-sided paired test, Hollander and Wolfe depression data, as worked in R's `wilcox.test` help page:
  V = 40, p = 0.01953 (exact).
- Exact Wilcoxon signed-rank critical values for n = 10 (standard tables): one-sided 0.05 -> 10, 0.025 -> 8,
  0.01 -> 5, 0.005 -> 3.
- Holm-Bonferroni worked example (p = 0.01, 0.04, 0.03, 0.005, alpha 0.05): H1 and H4 rejected, H2 and H3 not.
- Quantile type 7 of 1..10 (R `quantile`; Hyndman and Fan 1996, doi:10.2307/2684934): 1, 3.25, 5.5, 7.75, 10.
- Wilson score intervals, Newcombe 1998 Table I (doi:10.1002/(SICI)1097-0258(19980430)17:8<857::AID-SIM777>3.0.CO;2-E):
  81/263 -> 0.2553-0.3662, 15/148 -> 0.0624-0.1605, 0/20 -> 0-0.1611, 1/29 -> 0.0061-0.1718.
