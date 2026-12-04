"""RP-175 Round 6 power recheck (standalone research script).

Recomputes power or the minimum detectable effect (MDE) of every `contrast` and
`reanalysis` entry of docs/lab/round6/experiments-r6.md at the family Holm worst
case (alpha / m_family) and the round-level Holm worst case (alpha / m_round),
and runs a Holm step-down simulation over scenario p-value models.

Run:  python -I docs/lab/round6/tools/power_recheck.py [--rp175]
(default: the entries as registered after the RP-175 fixes; --rp175: the original
analysis that docs/lab/round6/power-recheck.md reports)
Prints one JSON document (sorted keys) to stdout; writes no file; standard
library only; no network; fixed seeds (20261203 family). Exit 1 when the
experiments index has contrast/reanalysis ids this script does not cover, or
the other way round.

Effect sources: docs/lab/paper/experiments.md (X2 ceiling, X3 rho, X4 80/80,
X6 metric misassignments, X7 ND share) and docs/lab/paper/exp/x8-results.md
(P-text key 20/30, tempo 1/30). Where no source exists the MDE is reported.
"""

import json
import math
import random
import re
import sys
from pathlib import Path

SEED = 20261203
ALPHA = 0.05
HERE = Path(__file__).resolve().parent
EXPERIMENTS = HERE.parent / "experiments-r6.md"

# ---------------------------------------------------------------- helpers


def norm_cdf(x):
    return 0.5 * math.erfc(-x / math.sqrt(2.0))


def norm_ppf(p):
    lo, hi = -40.0, 40.0
    for _ in range(200):
        mid = (lo + hi) / 2
        if norm_cdf(mid) < p:
            lo = mid
        else:
            hi = mid
    return (lo + hi) / 2


def _betacf(a, b, x):
    qab, qap, qam = a + b, a + 1.0, a - 1.0
    c, d = 1.0, 1.0 - qab * x / qap
    d = 1.0 / (d if abs(d) > 1e-300 else 1e-300)
    h = d
    for m in range(1, 300):
        m2 = 2 * m
        aa = m * (b - m) * x / ((qam + m2) * (a + m2))
        d = 1.0 + aa * d
        d = 1.0 / (d if abs(d) > 1e-300 else 1e-300)
        c = 1.0 + aa / c if abs(c) > 1e-300 else 1e300
        h *= d * c
        aa = -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2))
        d = 1.0 + aa * d
        d = 1.0 / (d if abs(d) > 1e-300 else 1e-300)
        c = 1.0 + aa / c if abs(c) > 1e-300 else 1e300
        de = d * c
        h *= de
        if abs(de - 1.0) < 1e-14:
            break
    return h


def betainc(a, b, x):
    if x <= 0:
        return 0.0
    if x >= 1:
        return 1.0
    lbt = math.lgamma(a + b) - math.lgamma(a) - math.lgamma(b) + a * math.log(x) + b * math.log(1 - x)
    if x < (a + 1) / (a + b + 2):
        return math.exp(lbt) * _betacf(a, b, x) / a
    return 1.0 - math.exp(lbt) * _betacf(b, a, 1 - x) / b


def t_sf(t, df):
    x = df / (df + t * t)
    tail = 0.5 * betainc(df / 2.0, 0.5, x)
    return tail if t > 0 else 1.0 - tail


def t_crit(alpha, df):
    lo, hi = 0.0, 200.0
    for _ in range(200):
        mid = (lo + hi) / 2
        if t_sf(mid, df) > alpha:
            lo = mid
        else:
            hi = mid
    return hi


def log_binom_pmf(k, n, p):
    if p <= 0:
        return 0.0 if k == 0 else -math.inf
    if p >= 1:
        return 0.0 if k == n else -math.inf
    return (math.lgamma(n + 1) - math.lgamma(k + 1) - math.lgamma(n - k + 1)
            + k * math.log(p) + (n - k) * math.log(1 - p))


def binom_cdf(k, n, p):
    if k < 0:
        return 0.0
    return min(1.0, sum(math.exp(log_binom_pmf(i, n, p)) for i in range(0, min(k, n) + 1)))


def binom_sf(k, n, p):  # P(X >= k)
    if k <= 0:
        return 1.0
    return min(1.0, sum(math.exp(log_binom_pmf(i, n, p)) for i in range(k, n + 1)))


def binom_lower_test(n, p0, alpha):
    """Largest k with P(X <= k | p0) <= alpha (H1: p < p0); -1 if none."""
    k = -1
    while binom_cdf(k + 1, n, p0) <= alpha:
        k += 1
    return k


def binom_upper_test(n, p0, alpha):
    """Smallest k with P(X >= k | p0) <= alpha (H1: p > p0)."""
    k = n + 1
    while k - 1 >= 0 and binom_sf(k - 1, n, p0) <= alpha:
        k -= 1
    return k


def mcnemar_power(n, p_disc, q, alpha):
    """Exact conditional one-sided McNemar power: D ~ Bin(n, p_disc), b | D ~ Bin(D, q)."""
    total = 0.0
    for d in range(0, n + 1):
        pd = math.exp(log_binom_pmf(d, n, p_disc))
        if pd < 1e-15 or d == 0:
            continue
        kc = binom_upper_test(d, 0.5, alpha)
        if kc <= d:
            total += pd * binom_sf(kc, d, q)
    return total


def signed_rank_crit(n, alpha):
    """Smallest w with P(W+ >= w) <= alpha under H0 (exact, no ties)."""
    maxw = n * (n + 1) // 2
    counts = [0] * (maxw + 1)
    counts[0] = 1
    for i in range(1, n + 1):
        for w in range(maxw, i - 1, -1):
            counts[w] += counts[w - i]
    total = 2 ** n
    tail = 0
    for w in range(maxw, -1, -1):
        tail += counts[w]
        if tail / total > alpha:
            return w + 1
    return 0


def signed_rank_power(n, d, alpha, reps, rng):
    crit = signed_rank_crit(n, alpha)
    if crit > n * (n + 1) // 2:
        return 0.0
    hits = 0
    for _ in range(reps):
        x = [rng.gauss(d, 1.0) for _ in range(n)]
        order = sorted(range(n), key=lambda i: abs(x[i]))
        wplus = sum(r + 1 for r, i in enumerate(order) if x[i] > 0)
        if wplus >= crit:
            hits += 1
    return hits / reps


def t_power(n, d, alpha, reps, rng):
    tc = t_crit(alpha, n - 1)
    hits = 0
    for _ in range(reps):
        x = [rng.gauss(d, 1.0) for _ in range(n)]
        m = sum(x) / n
        s = math.sqrt(sum((v - m) ** 2 for v in x) / (n - 1))
        if s > 0 and m / (s / math.sqrt(n)) > tc:
            hits += 1
    return hits / reps


def t_mde_d(n, alpha, power=0.8):
    """Standardised one-sample MDE by the noncentral approximation tc + z_power."""
    return (t_crit(alpha, n - 1) + norm_ppf(power)) / math.sqrt(n)


def wilson_upper(k, n, z=1.959964):
    p = k / n
    den = 1 + z * z / n
    centre = p + z * z / (2 * n)
    half = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n))
    return (centre + half) / den


def auc_null_crit(n1, n2, alpha):
    se = math.sqrt((n1 + n2 + 1) / (12.0 * n1 * n2))
    return 0.5 + norm_ppf(1 - alpha) * se


def auc_power(n1, n2, true_auc, crit, reps, rng):
    delta = math.sqrt(2) * norm_ppf(true_auc)
    hits = 0
    for _ in range(reps):
        a = [rng.gauss(delta, 1) for _ in range(n1)]
        b = sorted(rng.gauss(0, 1) for _ in range(n2))
        u = 0
        for v in a:
            lo, hi = 0, n2
            while lo < hi:
                mid = (lo + hi) // 2
                if b[mid] < v:
                    lo = mid + 1
                else:
                    hi = mid
            u += lo
        if u / (n1 * n2) > crit:
            hits += 1
    return hits / reps


def perm_rho_crit(n, alpha, reps, rng):
    """Upper alpha quantile of Spearman rho under random permutation (no ties)."""
    base = list(range(n))
    mean = (n - 1) / 2.0
    den = sum((v - mean) ** 2 for v in base)
    vals = []
    for _ in range(reps):
        perm = base[:]
        rng.shuffle(perm)
        vals.append(sum((a - mean) * (b - mean) for a, b in zip(base, perm)) / den)
    vals.sort()
    return vals[min(reps - 1, int(math.ceil((1 - alpha) * reps)))]


def r(x, nd=4):
    return None if x is None else round(x, nd)


# ---------------------------------------------------------------- coverage


def index_ids():
    text = EXPERIMENTS.read_text(encoding="utf-8")
    ids = {}
    for m in re.finditer(r"^\| \[(E\d+)\]\(#e\d+\) \| [^|]* \| (\w+) \|", text, re.M):
        ids[m.group(1)] = m.group(2)
    return ids


# ---------------------------------------------------------------- analysis


def analyse_rp175():
    """The RP-175 analysis of the entries as they stood before the fixes (reproduces power-recheck.md)."""
    rng = random.Random(SEED)
    m_round = 18
    a_round = ALPHA / m_round
    REPS = 20000
    out = {"seed": SEED, "alpha": ALPHA, "m_round": m_round, "alpha_round_first_step": r(a_round, 6)}
    rows = {}

    def row(eid, **kw):
        kw["id"] = eid
        rows[eid] = kw

    # Signed-rank designs (normal paired differences, standardised d)
    sr = {}
    for n, d in [(24, 0.55), (12, 0.8), (24, 1.0)]:
        sr[(n, d, "fam")] = signed_rank_power(n, d, ALPHA, REPS, rng)
        sr[(n, d, "round")] = signed_rank_power(n, d, a_round, REPS, rng)
    sr_d_round_24 = None
    for d10 in range(55, 140, 5):
        if signed_rank_power(24, d10 / 100, a_round, 4000, rng) >= 0.8:
            sr_d_round_24 = d10 / 100
            break
    sr_d_round_12 = None
    for d10 in range(80, 220, 10):
        if signed_rank_power(12, d10 / 100, a_round, 4000, rng) >= 0.8:
            sr_d_round_12 = d10 / 100
            break

    row("E02", weight="contrast", family="C02-R1", m_family=1, n=24, test="exact Wilcoxon signed-rank, one-sided",
        effect="d 0.55 (power sentence)", source="none (power sentence only)",
        power_family=r(sr[(24, 0.55, "fam")]), power_round=r(sr[(24, 0.55, "round")]),
        mde_round_d=sr_d_round_24,
        note="flat single SECTION makes realised section count 1 and order trivially wrong whenever the brief "
             "target has >1 section: paired differences all positive, exact p = 2^-24 = 6e-8 by construction",
        flags=["trivial"])
    row("E17", weight="contrast", family="C17-R3", m_family=1, n=24, test="exact Wilcoxon signed-rank, one-sided",
        effect="d 0.55 (as E02)", source="none", power_family=r(sr[(24, 0.55, "fam")]),
        power_round=r(sr[(24, 0.55, "round")]), mde_round_d=sr_d_round_24, flags=[])
    row("E47", weight="contrast", family="C04-R3", m_family=1, n=24, test="exact Wilcoxon signed-rank, one-sided",
        effect="d 0.55 (power sentence); random-locator baseline near 0 makes d >= 1 plausible", source="none",
        power_family=r(sr[(24, 0.55, "fam")]), power_round=r(sr[(24, 0.55, "round")]),
        power_round_at_d1=r(sr[(24, 1.0, "round")]), flags=[])

    # E29 best-of-12 saturation
    sat = {str(p): r(1 - (1 - p) ** 12) for p in (0.05, 0.1, 0.2, 0.3, 0.5, 0.7)}
    row("E29", weight="contrast", family="C06-R1", m_family=1, n=24, test="exact Wilcoxon signed-rank, one-sided",
        effect="d 0.55 (power sentence)", source="X2 ceiling (24/24 key, tempo, metre) and X8 declared-scale share 0.98",
        power_family=r(sr[(24, 0.55, "fam")]), power_round=r(sr[(24, 0.55, "round")]),
        best_of_12_satisfaction_by_single_seed_rate=sat,
        note="O (best of 12) is satisfied with prob 1-(1-p)^12; at single-seed rate p >= 0.3 O >= 0.986, so L - O "
             "is bounded near 0 and differences are mostly zero (ties dropped): the d 0.55 premise is implausible",
        flags=["underpowered", "inconsistent"])

    row("E31", weight="contrast", family="C18-R2", m_family=1, n=12, test="exact Wilcoxon signed-rank, one-sided",
        effect="d 0.8 (power sentence)", source="none", power_family=r(sr[(12, 0.8, "fam")]),
        power_round=r(sr[(12, 0.8, "round")]), mde_round_d=sr_d_round_12,
        note="support also needs diversity (mean pairwise R6-019 fingerprint distance) non-inferior to C at margin "
             "0.05 with n = 12; more fingerprint links lowers fingerprint distance on the same representation, so "
             "the two conjuncts pull against each other",
        flags=["underpowered", "inconsistent"])
    row("E43", weight="contrast", family="C13-R1", m_family=2, n=12, test="exact Wilcoxon signed-rank vs threshold 0.8",
        effect="d 0.8 (power sentence)", source="X6: 2 of 7 tested metrics misassigned, 1 not measurable",
        power_family=r(signed_rank_power(12, 0.8, ALPHA / 2, REPS, rng)), power_round=r(sr[(12, 0.8, "round")]),
        note="the mean signed rho over ~100 metrics must exceed 0.8; X6 suggests several metrics do not respond, so "
             "the plausible effect is below the threshold (null or contrary); not a power defect", flags=[])

    # Cluster t tests
    def tblock(n, m_family):
        return {"mde_d_family": r(t_mde_d(n, ALPHA / m_family)), "mde_d_round": r(t_mde_d(n, a_round))}

    e04 = tblock(12, 1)
    row("E04", weight="contrast", family="C15-R2", m_family=1, n=12, test="one-sided cluster t vs recall 0.8",
        effect="none stated; power sentence is a Wilson half-width over 336 cases", source="none",
        power_family=r(t_power(12, 0.8, ALPHA, REPS, rng)), power_round=r(t_power(12, 0.8, a_round, REPS, rng)),
        **e04, mde_recall_at_sd_0_10={"family": r(0.8 + 0.1 * e04["mde_d_family"]),
                                       "round": r(0.8 + 0.1 * e04["mde_d_round"])},
        mde_d_round_if_24_songs=r(t_mde_d(24, a_round)),
        note="power sentence (Wilson about 0.05 over cases) does not describe the registered 12-cluster t test; the "
             "primary uses the shipped threshold, so the calibration split is not needed for it",
        flags=["inconsistent", "underpowered"])

    e32 = tblock(12, 1)
    ff = {}
    for nneg in (60, 200):
        kmax = max(k for k in range(nneg + 1) if wilson_upper(k, nneg) <= 0.1) if wilson_upper(0, nneg) <= 0.1 else -1
        ff[str(nneg)] = {"max_false_flags": kmax,
                         "p_pass_at_rate_0.05": r(binom_cdf(kmax, nneg, 0.05)),
                         "p_pass_at_rate_0.03": r(binom_cdf(kmax, nneg, 0.03))}
    row("E32", weight="contrast", family="C18-R4", m_family=1, n=12, test="one-sided cluster t vs recall 0.8",
        effect="none stated", source="none", **e32,
        mde_recall_at_sd_0_15={"family": r(0.8 + 0.15 * e32["mde_d_family"]),
                               "round": r(0.8 + 0.15 * e32["mde_d_round"])},
        false_flag_conjunct=ff,
        power_sim_d_0_67={"family": r(t_power(12, 0.67, ALPHA, REPS, rng)), "round": r(t_power(12, 0.67, a_round, REPS, rng))},
        note="threshold is tuned to false-flag <= 0.05 on calibration, so at test the Wilson-upper <= 0.1 conjunct "
             "over 60 negatives passes with low probability; per-song recall over 5 positives is a 6-point lattice",
        flags=["underpowered", "inconsistent"])

    e50 = {str(k): {"mde_d_family": r(t_mde_d(k, ALPHA)), "mde_d_round": r(t_mde_d(k, a_round))} for k in (15, 25, 40)}
    row("E50", weight="contrast", family="C05-R3", m_family=1, n="reachable codes (unstated)",
        test="one-sided paired t on code-level means", effect="5 points (McNemar sentence)", source="none",
        mde_by_codes=e50,
        power_sim_25_codes_d_0_8={"family": r(t_power(25, 0.8, ALPHA, REPS, rng)), "round": r(t_power(25, 0.8, a_round, REPS, rng))},
        note="power sentence is about item-level McNemar at alpha 0.0167 over 1,000 pairs; the registered primary is "
             "a code-level t whose n (reachable codes) is not stated",
        flags=["inconsistent"])

    # E52: ceiling makes t undefined; alternatives
    crit240_f = binom_upper_test(240, 0.90, ALPHA)
    crit240_r = binom_upper_test(240, 0.90, a_round)
    row("E52", weight="contrast", family="C01-R4", m_family=1, n=10, test="one-sided cluster t vs accuracy 0.90 (10 seeds)",
        effect="KK accuracy on clear 8-bar diatonic passages near 1", source="literature expectation; no paper result",
        sign_test_min_p_10=r(0.5 ** 10, 6), sign_test_p_9_of_10=r(binom_sf(9, 10, 0.5), 6),
        exact_binomial_240={"crit_family": crit240_f, "crit_round": crit240_r,
                            "power_round_at_0.95": r(binom_sf(crit240_r, 240, 0.95)),
                            "power_round_at_0.97": r(binom_sf(crit240_r, 240, 0.97))},
        note="if every seed scores 1.0 the t statistic is undefined (zero variance); conjunct chord_following_upper "
             "<= 0.10 is 0 by construction for notes_only (it never reads the chord map) and unnamed otherwise",
        flags=["inconsistent", "support_without_test"])

    # Binomial designs
    def lower_block(n, p0, p1s, m_family):
        kf = binom_lower_test(n, p0, ALPHA / m_family)
        kr = binom_lower_test(n, p0, a_round)
        return {"crit_family": kf, "crit_round": kr,
                "power": {str(p1): {"family": r(binom_cdf(kf, n, p1)), "round": r(binom_cdf(kr, n, p1))} for p1 in p1s},
                "p_if_zero_events": r((1 - p0) ** n, 8)}

    row("E05", weight="contrast", family="C05-R2", m_family=1, n=600, test="one-sided exact binomial vs 0.05",
        effect="false-pass near 0", source="X4 invalid content refused 80/80",
        **lower_block(600, 0.05, (0.0, 0.02, 0.03, 0.04), 1),
        note="stratified fixed classes make the binomial conservative; OK", flags=[])
    row("E06", weight="contrast", family="C07-R3", m_family=1, n="300 per condition (primary condition unnamed)",
        test="one-sided exact binomial vs 0.10", effect="false refusal near 0", source="X4 control 80/80 accepted (no locks)",
        **lower_block(300, 0.10, (0.0, 0.05, 0.07), 1),
        note="power is ample at n 300; the primary population is '300 per condition' without naming the condition "
             "or a pooling rule, so the one p has no defined n",
        flags=["inconsistent"])
    e08 = lower_block(400, 0.01, (0.0, 0.001, 0.003), 1)
    n_needed = math.ceil(math.log(a_round) / math.log(0.99))
    row("E08", weight="contrast", family="C09-R1", m_family=1, n=400, test="one-sided exact binomial vs 0.01",
        effect="loss rate 0", source="design property", **e08, n_for_round_level_with_zero_losses=n_needed,
        e08_n1000=lower_block(1000, 0.01, (0.0, 0.001, 0.003), 1),
        note="min achievable p is 0.99^400 = 0.018 > 0.05/18, so E08 can never pass at the round level; one loss "
             "already fails the family test; support 'loss_rate < 0.01' disagrees with the falsifier 'any loss'",
        flags=["underpowered", "inconsistent"])

    def upper_block(n, p0, p1s, m_family):
        kf = binom_upper_test(n, p0, ALPHA / m_family)
        kr = binom_upper_test(n, p0, a_round)
        mde_f = next(p / 100 for p in range(1, 100) if binom_sf(kf, n, p / 100) >= 0.8)
        mde_r = next(p / 100 for p in range(1, 100) if binom_sf(kr, n, p / 100) >= 0.8)
        return {"crit_family": kf, "crit_round": kr, "mde_share_family": mde_f, "mde_share_round": mde_r,
                "power": {str(p1): {"family": r(binom_sf(kf, n, p1)), "round": r(binom_sf(kr, n, p1))} for p1 in p1s}}

    row("E10", weight="contrast", family="C13-R3", m_family=1, n=24, test="one-sided exact binomial vs 0.05",
        effect="unknown exploit share", source="none (X7: composite near-uncorrelated with objectives)",
        **upper_block(24, 0.05, (0.1, 0.2, 0.3), 1),
        note="null 0.05 is not the random-search arm the design registers: noise alone (composite up, adherence "
             "down in 2 of 3 seeds) can exceed 0.05, so rejection does not isolate exploitation",
        flags=["inconsistent", "underpowered"])

    e11 = {}
    for pd in (0.02, 0.1, 0.2, 0.3):
        e11[str(pd)] = {"family": r(mcnemar_power(48, pd, 0.75, ALPHA)), "round": r(mcnemar_power(48, pd, 0.75, a_round))}
    e11_96 = {str(pd): r(mcnemar_power(96, pd, 0.75, ALPHA)) for pd in (0.1, 0.2)}
    row("E11", weight="contrast", family="C14-R1", m_family=1, n=48, test="exact McNemar, one-sided",
        effect="discordance near 0", source="X2 ceiling: stated attributes met in every seed; E29: plan-level fields "
        "do not vary with seed", mcnemar_power_split_0_75=e11, mcnemar_power_n96_family=e11_96,
        note="pools are seeds of one plan; R6-007 pass rate is plan-level and identical across a pool, so any ranker "
             "picks the same pass value: discordant pairs about 0 and p = 1 by construction",
        flags=["trivial", "underpowered"])

    # E03 permutation rho
    row("E03", weight="contrast", family="C16-R1", m_family=1, n="8 songs x 33 points per parameter (5 parameters)",
        test="permutation test of rho = 0 per parameter", effect="rho >= 0.9", source="X3: density rho 0.97-0.98, "
        "energy rho 0.26-0.89", crit_rho_per_song_round=r(norm_ppf(1 - a_round) / math.sqrt(32)),
        crit_rho_per_song_round_permutation=r(perm_rho_crit(33, a_round, REPS, random.Random(SEED + 3))),
        song_level_sign_test_min_p_8=r(0.5 ** 8, 6),
        note="the permutation null rho = 0 is rejected by any weak monotone parameter (X3 energy); support is decided "
             "by the point estimate median_rho >= 0.9, not the test; five parameters give five primaries in one family",
        flags=["trivial", "support_without_test", "inconsistent"])

    # E59 AUC
    cf = auc_null_crit(24, 72, ALPHA)
    cr = auc_null_crit(24, 72, a_round)
    row("E59", weight="contrast", family="C13-R1", m_family=2, n="24 songs vs 72 controls per generator",
        test="one-sided permutation AUC = 0.5, intersection-union over 3 generators", effect="AUC near 1 vs constant chord",
        source="none", auc_crit_family=r(cf), auc_crit_round=r(cr),
        power_round_at_auc_0_7=r(auc_power(24, 72, 0.7, cr, 4000, rng)),
        note="the null AUC = 0.5 is rejected at AUC 0.62 (family) / 0.69 (round); a composite that ranks random notes "
             "above a real song 1 time in 3 would 'support'", flags=["trivial"])

    # E63 non-inferiority
    e63 = {"n_heldout": 22, "n_tuning": 30, "margin": 0.10, "true_difference": 0.0, "grid": {}}
    for sd in (0.10, 0.15, 0.20, 0.25):
        se = sd * math.sqrt(1 / 22 + 1 / 30)
        e63["grid"][str(sd)] = {
            "power_normal_family": r(norm_cdf(0.10 / se - norm_ppf(0.95))),
            "power_normal_round": r(norm_cdf(0.10 / se - norm_ppf(1 - a_round))),
            "power_margin_0_15_family": r(norm_cdf(0.15 / se - norm_ppf(0.95))),
            "n_heldout_needed_family": (lambda need: None if need <= 0 else math.ceil(sd * sd / need))(
                (0.10 / (norm_ppf(0.95) + norm_ppf(0.8))) ** 2 - sd * sd / 30),
        }
    se_own = 0.15 / 1.959964
    e63["own_precision_sentence"] = {"implied_se": r(se_own),
                                     "power_family": r(norm_cdf(0.10 / se_own - norm_ppf(0.95))),
                                     "power_round": r(norm_cdf(0.10 / se_own - norm_ppf(1 - a_round)))}
    boot = {}
    brng = random.Random(SEED + 63)
    for sd in (0.15, 0.20):
        hits = 0
        nsim, nboot = 300, 500
        for _ in range(nsim):
            h = [min(1, max(0, brng.gauss(0.7, sd))) for _ in range(22)]
            t = [min(1, max(0, brng.gauss(0.7, sd))) for _ in range(30)]
            diffs = sorted(sum(brng.choices(h, k=22)) / 22 - sum(brng.choices(t, k=30)) / 30 for _ in range(nboot))
            if diffs[int(0.05 * nboot)] > -0.10:
                hits += 1
        boot[str(sd)] = r(hits / nsim)
    e63["power_bootstrap_family"] = boot
    e63["n_heldout_at_30_sealed"] = {str(sd): {"margin_0_10": r(norm_cdf(0.10 / (sd * math.sqrt(1 / 40 + 1 / 30)) - norm_ppf(0.95))),
                                               "margin_0_15": r(norm_cdf(0.15 / (sd * math.sqrt(1 / 40 + 1 / 30)) - norm_ppf(0.95)))}
                                     for sd in (0.15, 0.20)}
    out["e63"] = e63
    row("E63", weight="contrast", family="C01-R3", m_family=1, n="22 held-out vs 30 tuning prompts",
        test="one-sided non-inferiority (bootstrap lower bound), margin 0.10", effect="true difference 0",
        source="X8: P-text key 20/30 (30/30 after fix), tempo 1/30 (hint not in text)",
        power_family=e63["own_precision_sentence"]["power_family"], power_round=e63["own_precision_sentence"]["power_round"],
        note="tempo is a hint for P001..P040 (not in the prompt text, so P-text misses it by construction) but stated "
             "in the sealed briefs' text; the held-out mix of sources shifts the rate independently of generalisation",
        flags=["underpowered", "inconsistent"])

    for eid in ("E56", "E57", "E58"):
        row(eid, weight="reanalysis", family=None, m_family=0, n={"E56": 30, "E57": 30, "E58": 183}[eid],
            test="descriptive (no p)", effect="n/a", source="X8", flags=[],
            note="descriptive, no family, moves nothing; consistent with the conventions")

    # Holm step-down simulation over scenario p models
    z95 = norm_ppf(0.95)
    scen = {
        "E02": ("fixed", 6e-8, "trivial by construction"),
        "E03": ("fixed", 1e-4, "permutation null rejected (min p of 10,000 permutations)"),
        "E04": ("power", t_power(12, 0.8, ALPHA, 4000, rng), "recall 0.88 at SD 0.10 (d 0.8)"),
        "E05": ("fixed", (0.95) ** 600, "0 false passes"),
        "E06": ("fixed", (0.9) ** 300, "0 false refusals"),
        "E08": ("fixed", 0.99 ** 400, "0 losses, minimum achievable p"),
        "E10": ("power", binom_sf(binom_upper_test(24, 0.05, ALPHA), 24, 0.2), "exploit share 0.2"),
        "E11": ("fixed", 1.0, "no discordant pairs"),
        "E17": ("power", sr[(24, 0.55, "fam")], "d 0.55"),
        "E29": ("power", 0.10, "ceiling, mostly tied"),
        "E31": ("power", sr[(12, 0.8, "fam")], "d 0.8"),
        "E32": ("power", t_power(12, 0.67, ALPHA, 4000, rng), "recall 0.9 at SD 0.15"),
        "E43": ("power", 0.10, "X6 suggests below threshold"),
        "E47": ("power", sr[(24, 1.0, "fam")], "d 1.0"),
        "E50": ("power", t_power(25, 0.8, ALPHA, 4000, rng), "d 0.8 over 25 codes"),
        "E52": ("fixed", 0.5 ** 10, "ceiling, sign-test fallback 10/10"),
        "E59": ("fixed", 1e-4, "composite separates every generator"),
        "E63": ("power", e63["grid"]["0.2"]["power_normal_family"], "SD 0.20, true difference 0"),
    }
    hrng = random.Random(SEED + 90)
    counts = [0] * (m_round + 1)
    trivial = ("E02", "E03", "E11", "E59")
    nt_counts = [0] * (m_round + 1)
    per = {k: 0 for k in scen}
    nsim = 20000
    keys = sorted(scen)
    for _ in range(nsim):
        ps = []
        for k in keys:
            kind, val, _ = scen[k]
            if kind == "fixed":
                ps.append((val, k))
            else:
                mu = z95 + norm_ppf(min(max(val, 1e-6), 1 - 1e-6))
                ps.append((1 - norm_cdf(hrng.gauss(mu, 1.0)), k))
        ps.sort()
        rej = 0
        nt = 0
        for i, (p, k) in enumerate(ps):
            if p <= ALPHA / (m_round - i):
                rej += 1
                per[k] += 1
                nt += k not in trivial
            else:
                break
        counts[rej] += 1
        nt_counts[nt] += 1
    out["holm"] = {
        "scenarios": {k: {"kind": scen[k][0], "value": r(scen[k][1], 8), "basis": scen[k][2]} for k in keys},
        "expected_rejections": r(sum(i * c for i, c in enumerate(counts)) / nsim, 2),
        "p_at_least_10": r(sum(counts[10:]) / nsim),
        "distribution": {str(i): r(c / nsim) for i, c in enumerate(counts) if c},
        "per_entry_reject_rate": {k: r(per[k] / nsim) for k in keys},
        "trivial_entries": list(trivial),
        "nontrivial_expected": r(sum(per[k] for k in keys if k not in trivial) / nsim, 2),
        "nontrivial_p_at_least_10": r(sum(nt_counts[10:]) / nsim),
    }

    out["entries"] = [rows[k] for k in sorted(rows, key=lambda e: int(e[1:]))]
    out["flagged"] = [e["id"] for e in out["entries"] if e["flags"]]
    out["ok"] = [e["id"] for e in out["entries"] if not e["flags"]]
    return out



# ---------------------------------------------------------------- after the fixes


def entry_fields():
    """{Exx: {field name: text}} from the rendered entries of experiments-r6.md."""
    text = EXPERIMENTS.read_text(encoding="utf-8")
    parts = re.split(r"^## (E\d\d)$", text, flags=re.M)
    return {parts[k]: dict(re.findall(r"^- \*\*([^*]+)\*\*: (.*)$", parts[k + 1], flags=re.M))
            for k in range(1, len(parts) - 1, 2)}


def index_family():
    text = EXPERIMENTS.read_text(encoding="utf-8")
    return {m.group(1): (m.group(2), m.group(3)) for m in
            re.finditer(r"^\| \[(E\d+)\]\(#e\d+\) \| [^|]* \| (\w+) \| ([^|]*?) \|", text, re.M)}


def auc_se(theta, n1, n2):
    """Hanley-McNeil standard error of the Mann-Whitney AUC at true value theta."""
    q1 = theta / (2 - theta)
    q2 = 2 * theta * theta / (1 + theta)
    return math.sqrt((theta * (1 - theta) + (n1 - 1) * (q1 - theta ** 2) + (n2 - 1) * (q2 - theta ** 2)) / (n1 * n2))


def auc_above_power(theta, h0, n1, n2, alpha):
    return norm_cdf((theta - h0) / auc_se(theta, n1, n2) - norm_ppf(1 - alpha))


# Status of every RP-175 flagged entry after the lead's fixes (2026-12-03); `fixed` or the reason it stays flagged.
FIXES = {
    "E02": "fixed: primary scores form with a notes-only segmentation of the realised song (plan SECTIONs ignored); "
           "the flat-SECTION plan-level count is by_construction",
    "E03": "fixed: one-sided exact Wilcoxon of (rho - 0.9) over 24 songs; one p per entry (max over 5 parameters, "
           "intersection-union); the permutation test of rho = 0 is a secondary",
    "E04": "fixed: primary on all 24 songs at the shipped threshold; power sentence is the cluster-level t MDE; the "
           "split serves the calibrated-threshold secondary",
    "E06": "fixed: primary condition named (adjacent pairs, locks on, both principals pooled, n = 300)",
    "E08": "fixed: n = 1000 kills; support predicate loss_count == 0, matching the falsifier",
    "E10": "fixed: per-song exploit share unguarded minus random-search, exact Wilcoxon, n = 24",
    "E11": "fixed: weight census (no family, moves or p); leaves the contrast set",
    "E29": "fixed: primary is the anytime AUC of best-so-far satisfaction over evaluations 1-12 (does not saturate)",
    "E31": "fixed: 24 album briefs; diversity is a secondary check on a disjoint representation",
    "E32": "fixed: 2-fold cross-fit (24 test songs), 10 positives per song, 200 intended-reuse negatives",
    "E50": "fixed: at least 25 codes stated; power sentence is the code-level t MDE",
    "E52": "fixed: exact binomial on the 240 clear-class passages vs 0.90; chord-following (shipped named) moved to "
           "secondaries",
    "E59": "fixed: H0 AUC <= 0.75 per generator, intersection-union",
    "E63": "fixed: margin 0.15, 30 sealed briefs (40 held-out prompts), one text-only attribute set in both prompt sets",
}


def analyse_fixed():
    """Power or MDE of every contrast and reanalysis entry as registered after the fixes."""
    rng = random.Random(SEED + 175)
    idx = index_family()
    fams = {}
    for e, (w, fam) in idx.items():
        fam = fam.strip()
        if w == "contrast" and fam not in ("", "-"):
            fams.setdefault(fam, []).append(e)
    m_round = sum(len(v) for v in fams.values())
    a_round = ALPHA / m_round
    REPS = 20000
    out = {"seed": SEED + 175, "alpha": ALPHA, "m_round": m_round, "alpha_round_first_step": r(a_round, 6),
           "families": {k: sorted(v) for k, v in sorted(fams.items())}}
    rows = {}

    def mf(eid):
        fam = idx.get(eid, ("", ""))[1].strip()
        return len(fams.get(fam, [])) or 1

    def row(eid, **kw):
        kw["id"] = eid
        kw.setdefault("flags", [])
        kw["m_family"] = mf(eid) if kw.get("weight") == "contrast" else 0
        rows[eid] = kw

    def sr_pow(n, d, m_family=1):
        return {"family": r(signed_rank_power(n, d, ALPHA / m_family, REPS, rng)),
                "round": r(signed_rank_power(n, d, a_round, REPS, rng))}

    def sr_mde(n, alpha):
        for d100 in range(20, 300, 1):
            if signed_rank_power(n, d100 / 100, alpha, 4000, rng) >= 0.8:
                return d100 / 100
        return None

    def t_mde(n, m_family=1):
        return {"family": r(t_mde_d(n, ALPHA / m_family), 2), "round": r(t_mde_d(n, a_round), 2)}

    sr24 = sr_pow(24, 0.55)
    mde24 = {"family": sr_mde(24, ALPHA), "round": sr_mde(24, a_round)}
    for eid, fam_eff in (("E02", "d 0.55"), ("E17", "d 0.55"), ("E29", "d 0.55 on the anytime AUC (no ceiling)"),
                         ("E10", "d 0.55 (unknown share difference; MDE)")):
        row(eid, weight="contrast", n=24, test="exact Wilcoxon signed-rank, one-sided", effect=fam_eff,
            power=sr24, mde_d=mde24)
    row("E47", weight="contrast", n=24, test="exact Wilcoxon signed-rank, one-sided", effect="d 0.55 (d 1 plausible)",
        power=sr24, power_at_d1=sr_pow(24, 1.0), mde_d=mde24)
    # E03: Wilcoxon of (rho - 0.9) over 24 songs, intersection-union over 5 parameters
    p03 = sr_pow(24, 0.55)
    row("E03", weight="contrast", n=24, test="exact Wilcoxon signed-rank of (rho - 0.9), one-sided, intersection-union "
        "over 5 parameters (p = max)", effect="per parameter d 0.55; X3 density rho 0.97, energy 0.26-0.89",
        power_per_parameter=p03, mde_d=mde24, min_p_n24=r(0.5 ** 24, 10),
        power_iut_5_independent={"family": r(p03["family"] ** 5), "round": r(p03["round"] ** 5)},
        mde_d_iut_5={"family": next(d / 100 for d in range(50, 300) if signed_rank_power(24, d / 100, ALPHA, 4000, rng)
                                    ** 5 >= 0.8),
                     "round": next(d / 100 for d in range(50, 300) if signed_rank_power(24, d / 100, a_round, 4000, rng)
                                   ** 5 >= 0.8)},
        note="intersection-union needs every parameter above 0.9; a weak parameter (X3 energy) is a finding, not a "
             "power defect")
    # E31: 24 album briefs
    row("E31", weight="contrast", n=24, test="exact Wilcoxon signed-rank, one-sided", effect="d 0.8 (entry), MDE",
        power_at_d08=sr_pow(24, 0.8), mde_d=mde24)
    # E43 unchanged (C13-R1 has two members)
    row("E43", weight="contrast", n=12, test="exact Wilcoxon signed-rank vs 0.8, one-sided", effect="d 0.8",
        power=sr_pow(12, 0.8, mf("E43")), note="X6 suggests a likely null; a finding, not a power defect")
    # cluster t tests
    e04 = t_mde(24)
    row("E04", weight="contrast", n=24, test="one-sided cluster t on per-song recall vs 0.8", effect="MDE",
        mde_d=e04, mde_recall_at_sd_0_10={k: r(0.8 + 0.1 * v, 3) for k, v in e04.items()},
        power_at_d08={"family": r(t_power(24, 0.8, ALPHA, REPS, rng)), "round": r(t_power(24, 0.8, a_round, REPS, rng))})
    e32 = t_mde(24)
    ff = {}
    for nneg in (200,):
        kmax = max(k for k in range(nneg + 1) if wilson_upper(k, nneg) <= 0.1)
        ff[str(nneg)] = {"max_false_flags": kmax, "p_pass_at_rate_0.05": r(binom_cdf(kmax, nneg, 0.05)),
                         "p_pass_at_rate_0.03": r(binom_cdf(kmax, nneg, 0.03))}
    row("E32", weight="contrast", n=24, test="one-sided cluster t on per-song recall vs 0.8 (2-fold cross-fit)",
        effect="MDE", mde_d=e32, mde_recall_at_sd_0_15={k: r(0.8 + 0.15 * v, 3) for k, v in e32.items()},
        power_at_d067={"family": r(t_power(24, 0.67, ALPHA, REPS, rng)), "round": r(t_power(24, 0.67, a_round, REPS, rng))},
        false_flag_conjunct=ff)
    row("E50", weight="contrast", n=25, test="one-sided paired t on code-level mean differences", effect="MDE",
        mde_d=t_mde(25), power_at_d08={"family": r(t_power(25, 0.8, ALPHA, REPS, rng)),
                                       "round": r(t_power(25, 0.8, a_round, REPS, rng))})

    # binomial designs
    def lower(n, p0, p1s):
        kf = binom_lower_test(n, p0, ALPHA)
        kr = binom_lower_test(n, p0, a_round)
        return {"crit_family": kf, "crit_round": kr, "p_if_zero_events": r((1 - p0) ** n, 8),
                "power": {str(p1): {"family": r(binom_cdf(kf, n, p1)), "round": r(binom_cdf(kr, n, p1))} for p1 in p1s}}

    row("E05", weight="contrast", n=600, test="one-sided exact binomial vs 0.05", effect="false-pass 0.02",
        **lower(600, 0.05, (0.02, 0.03)), note="the primary counts the 600 invalid items (12 classes x 50)")
    row("E06", weight="contrast", n=300, test="one-sided exact binomial vs 0.10", effect="false refusal 0.05",
        **lower(300, 0.10, (0.05, 0.07)))
    row("E08", weight="contrast", n=1000, test="one-sided exact binomial vs 0.01", effect="loss rate 0.001",
        **lower(1000, 0.01, (0.001, 0.003)), n_min_round_zero_losses=math.ceil(math.log(a_round) / math.log(0.99)))
    kf = binom_upper_test(240, 0.90, ALPHA)
    kr = binom_upper_test(240, 0.90, a_round)
    row("E52", weight="contrast", n=240, test="one-sided exact binomial vs 0.90", effect="accuracy 0.97",
        crit_family=kf, crit_round=kr,
        power={str(p1): {"family": r(binom_sf(kf, 240, p1)), "round": r(binom_sf(kr, 240, p1))} for p1 in (0.95, 0.97)})
    # E59: AUC > 0.75 per generator, intersection-union
    m59 = mf("E59")
    pw = {str(t): {"family": r(auc_above_power(t, 0.75, 24, 72, ALPHA / m59)),
                   "round": r(auc_above_power(t, 0.75, 24, 72, a_round))} for t in (0.85, 0.9, 0.95)}
    mde59 = {}
    for lab, al in (("family", ALPHA / m59), ("round", a_round)):
        mde59[lab] = next(t / 100 for t in range(76, 100) if auc_above_power(t / 100, 0.75, 24, 72, al) ** 3 >= 0.8)
    row("E59", weight="contrast", n=24, test="one-sided bootstrap test of AUC <= 0.75 per generator (24 songs vs 72 "
        "controls), intersection-union over 3", effect="AUC 0.9", power_per_generator=pw,
        power_iut_at_0_9={k: r(v ** 3) for k, v in pw["0.9"].items()}, mde_auc_iut=mde59)
    # E63: margin 0.15, 40 held-out vs 30 tuning
    e63 = {}
    for sd in (0.15, 0.20, 0.25):
        se = sd * math.sqrt(1 / 40 + 1 / 30)
        e63[str(sd)] = {"family": r(norm_cdf(0.15 / se - norm_ppf(0.95))),
                        "round": r(norm_cdf(0.15 / se - norm_ppf(1 - a_round)))}
    row("E63", weight="contrast", n=40, test="one-sided non-inferiority (bootstrap lower bound), margin 0.15, 40 "
        "held-out vs 30 tuning prompts", effect="true difference 0", power_by_sd=e63)
    for eid, n in (("E56", 30), ("E57", 30), ("E58", 183)):
        row(eid, weight="reanalysis", n=n, test="descriptive (no p)", effect="n/a")

    # Sentence check against the rendered entries: n and test named in the Units field
    flds = entry_fields()
    test_rx = re.compile(r"Wilcoxon|binomial|McNemar|t test|non-inferiority|permutation|bootstrap|descriptive|"
                         r"no inferential test", re.I)
    for eid, rw in rows.items():
        units = flds.get(eid, {}).get("Units, sample size and power or precision", "")
        if not re.search(r"\bn = %s\b" % format(rw["n"], ",").replace(",", ",?"), units):
            rw["flags"].append("n_not_in_power_sentence")
        if not test_rx.search(units):
            rw["flags"].append("test_not_in_power_sentence")
        if rw["weight"] == "contrast" and "one-sided alpha 0.05" not in units:
            rw["flags"].append("alpha_not_in_power_sentence")
        if eid in FIXES:
            rw["rp175_fix"] = FIXES[eid]
    out["e11"] = {"weight": idx.get("E11", ("?", ""))[0], "rp175_fix": FIXES["E11"]}

    # Holm step-down simulation over scenario p models (no trivial nulls remain)
    z95 = norm_ppf(0.95)
    scen = {
        "E02": ("power", rows["E02"]["power"]["family"], "d 0.55, n 24"),
        "E03": ("power", 0.10, "X3 energy rho 0.26-0.89 below 0.9; intersection-union needs every parameter"),
        "E04": ("power", rows["E04"]["power_at_d08"]["family"], "d 0.8, n 24"),
        "E05": ("fixed", 0.95 ** 600, "0 false passes in 600"),
        "E06": ("fixed", 0.9 ** 300, "0 false refusals in 300"),
        "E08": ("fixed", 0.99 ** 1000, "0 losses in 1000"),
        "E10": ("power", rows["E10"]["power"]["family"], "d 0.55, n 24 (effect unknown)"),
        "E17": ("power", rows["E17"]["power"]["family"], "d 0.55"),
        "E29": ("power", rows["E29"]["power"]["family"], "d 0.55 on the anytime AUC"),
        "E31": ("power", rows["E31"]["power_at_d08"]["family"], "d 0.8, n 24"),
        "E32": ("power", rows["E32"]["power_at_d067"]["family"], "recall 0.9 at SD 0.15, n 24"),
        "E43": ("power", 0.10, "X6 suggests below threshold"),
        "E47": ("power", rows["E47"]["power_at_d1"]["family"], "d 1.0"),
        "E50": ("power", rows["E50"]["power_at_d08"]["family"], "d 0.8 over 25 codes"),
        "E52": ("power", rows["E52"]["power"]["0.97"]["family"], "accuracy 0.97 over 240 passages"),
        "E59": ("power", rows["E59"]["power_iut_at_0_9"]["family"], "AUC 0.9 against each generator"),
        "E63": ("power", rows["E63"]["power_by_sd"]["0.2"]["family"], "SD 0.20, true difference 0"),
    }
    scen = {k: v for k, v in scen.items() if k in fams.get(idx.get(k, ("", ""))[1].strip(), [])}
    hrng = random.Random(SEED + 90)
    keys = sorted(scen)
    m = len(keys)
    counts = [0] * (m + 1)
    per = {k: 0 for k in keys}
    nsim = 20000
    for _ in range(nsim):
        ps = []
        for k in keys:
            kind, val, _ = scen[k]
            if kind == "fixed":
                ps.append((val, k))
            else:
                mu = z95 + norm_ppf(min(max(val, 1e-6), 1 - 1e-6))
                ps.append((1 - norm_cdf(hrng.gauss(mu, 1.0)), k))
        ps.sort()
        rej = 0
        for i, (p, k) in enumerate(ps):
            if p <= ALPHA / (m_round - i):
                rej += 1
                per[k] += 1
            else:
                break
        counts[rej] += 1
    out["holm"] = {
        "scenarios": {k: {"kind": scen[k][0], "value": r(scen[k][1], 8), "basis": scen[k][2]} for k in keys},
        "expected_rejections": r(sum(i * c for i, c in enumerate(counts)) / nsim, 2),
        "p_at_least_6": r(sum(counts[6:]) / nsim), "p_at_least_10": r(sum(counts[10:]) / nsim),
        "distribution": {str(i): r(c / nsim) for i, c in enumerate(counts) if c},
        "per_entry_reject_rate": {k: r(per[k] / nsim) for k in keys},
        "trivial_entries": [],
    }
    want = {e for e, (w, _) in idx.items() if w in ("contrast", "reanalysis")}
    have = set(rows)
    out["coverage"] = {"contrast": sum(1 for e in want if idx[e][0] == "contrast"),
                       "reanalysis": sum(1 for e in want if idx[e][0] == "reanalysis"),
                       "missing": sorted(want - have), "extra": sorted(have - want)}
    out["entries"] = [rows[k] for k in sorted(rows, key=lambda e: int(e[1:]))]
    out["flagged"] = [e["id"] for e in out["entries"] if e["flags"]]
    out["ok"] = [e["id"] for e in out["entries"] if not e["flags"]]
    return out


def main(argv):
    """Default: the entries as registered now (after the RP-175 fixes). `--rp175`: the original RP-175 analysis."""
    if "--rp175" in argv:
        print(json.dumps(analyse_rp175(), indent=2, sort_keys=True))
        return 0
    out = analyse_fixed()
    print(json.dumps(out, indent=2, sort_keys=True))
    return 1 if out["coverage"]["missing"] or out["coverage"]["extra"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
