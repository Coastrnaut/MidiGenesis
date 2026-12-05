"""Shared helper of the planted analyses (MG-666 tests): a paired contrast summarised with the scripts/experiments/stats
module. The runner puts scripts/experiments on sys.path before it loads an analysis."""
import stats as S


def contrast(diffs, mde, extra=None):
    w = S.wilcoxon_signed_rank(diffs)
    lo, hi = S.bootstrap_ci(diffs, stat=S.median, resamples=2000)
    p = w["p_greater"]
    est = S.median(diffs)
    primary = {"metric": "planted paired difference (median)", "estimate": est, "interval": [lo, hi],
               "interval_method": "percentile bootstrap, quantile7, seed 20261203", "p_raw": p,
               "test": "wilcoxon_signed_rank_exact", "sided": "one-sided, greater", "mde": mde,
               "mde_unit": "standardised paired d", "n": w["n"], "support_predicate_raw": p < 0.05 and est > 0}
    if extra:
        primary.update(extra)
    outcome = "support" if primary["support_predicate_raw"] else ("contrary" if (est < 0 and p > 0.95) else "null")
    return {"outcome": outcome, "primary": primary}
