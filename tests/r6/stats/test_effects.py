"""governance.r6_stats_effects (MG-710, R6-124): effect sizes and intervals in scripts/experiments/stats.py.

  python -I tests/r6/stats/test_effects.py [--evidence FILE]

Checks: published values (effects_reference.json: Newcombe 1998 Table II, the paired Table III methods 8 and 10 with
the MG-1129 exact goldens, Shrout and Fleiss 1979 ICC(1,1)); every
other value against a hand computation written here independently of the package; the planted clustered table (8
clusters x 10 identical cases) gives the wider clustered interval; one unit per cluster equals the case-level interval;
eight fields on every row and the zero count beside every rank-biserial; edge cases; BCa labelled sensitivity only and
no entry naming BCa or a Newcombe interval as a method; defaults 10,000 resamples, seed 20261203. Offline.
"""
import inspect
import json
import math
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))  # python -I leaves the script directory off sys.path
import freeze  # noqa: E402
import stats as S  # noqa: E402

FIELDS = ("effect", "estimate", "interval", "level", "method", "n_units", "n_clusters", "zeros")
R = 1000  # resamples for the checks that do not test the defaults
failures, notes, rows = [], {}, []


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def near(a, b, tol=1e-9):
    return (math.isinf(a) and math.isinf(b)) or (math.isnan(a) and math.isnan(b)) or abs(a - b) <= tol


def keep(row):
    rows.append(row)
    return row


# ---------------------------------------------------------------- hand computations (independent of the package)

def h_median(v):
    v = sorted(v)
    n = len(v)
    return v[n // 2] if n % 2 else (v[n // 2 - 1] + v[n // 2]) / 2


def h_wilson(k, n, z=1.959963984540054):
    p = k / n
    centre = (2 * n * p + z * z) / (2 * (n + z * z))
    half = z * math.sqrt(z * z + 4 * n * p * (1 - p)) / (2 * (n + z * z))
    return max(0.0, centre - half), min(1.0, centre + half)


def h_rank_biserial(d):
    nz = sorted((abs(x), x) for x in d if x != 0)
    ranks, i = [], 0
    while i < len(nz):
        j = i
        while j + 1 < len(nz) and nz[j + 1][0] == nz[i][0]:
            j += 1
        ranks += [((i + 1 + j + 1) / 2, nz[k][1]) for k in range(i, j + 1)]
        i = j + 1
    wp, wm = sum(r for r, x in ranks if x > 0), sum(r for r, x in ranks if x < 0)
    return (wp - wm) / (wp + wm) if wp + wm else 0.0


def h_tail_ge(k, n, p):
    return sum(math.comb(n, i) * p ** i * (1 - p) ** (n - i) for i in range(k, n + 1))


def h_kendall(x, y):
    nc = nd = tx = ty = 0
    for i in range(len(x)):
        for j in range(i + 1, len(x)):
            s = (x[i] - x[j]) * (y[i] - y[j])
            nc += s > 0
            nd += s < 0
            tx += x[i] == x[j] and y[i] != y[j]
            ty += y[i] == y[j] and x[i] != x[j]
    return (nc - nd) / math.sqrt((nc + nd + tx) * (nc + nd + ty))


def h_icc1(groups):
    n = sum(len(g) for g in groups)
    k = len(groups)
    grand = sum(sum(g) for g in groups) / n
    ssb = sum(len(g) * (sum(g) / len(g) - grand) ** 2 for g in groups)
    ssw = sum((x - sum(g) / len(g)) ** 2 for g in groups for x in g)
    msb, msw = ssb / (k - 1), ssw / (n - k)
    n0 = (n - sum(len(g) ** 2 for g in groups) / n) / (k - 1)
    return (msb - msw) / (msb + (n0 - 1) * msw)


# ---------------------------------------------------------------- checks

def published():
    ref = json.loads((HERE / "effects_reference.json").read_text(encoding="utf-8"))
    for c in ref["newcombe_hybrid_score"]["cases"]:
        r = keep(S.risk_difference(c["k1"], c["n1"], c["k2"], c["n2"]))
        got = [round(v, 4) for v in r["interval"]]
        check(got == [c["low"], c["high"]], f"Newcombe Table II {c}: got {got}")
    t = ref["icc1"]
    r = keep(S.icc1(t["targets"], resamples=R))
    check(round(r["estimate"], 2) == t["icc"], f"Shrout-Fleiss ICC(1,1): {r['estimate']}")
    pr, fns, exact = ref["newcombe_paired"], {"m8": S.paired_risk_difference, "m10": S.paired_risk_difference_m10}, 0
    for c in pr["table3"]:  # MG-1129: printed Table III limits of methods 8 and 10 (null = not used)
        for m, f in fns.items():
            got = [round(v, 4) + 0.0 for v in keep(f(*c["table"]))["interval"]]
            ok = all(w is None or g == w for g, w in zip(got, c[m]))
            check(ok, f"Newcombe Table III {m} {c['table']}: got {got}")
    for c in pr["exact"]:  # the rulings-36 goldens to 1e-12 (60-digit values)
        for m, f in fns.items():
            got = keep(f(*c["table"], c["level"]))["interval"]
            for g, w in zip(got, map(float, c[m])):
                exact += 1
                check(abs(g - w) <= 1e-12 * max(abs(w), 1e-3), f"Newcombe {m} golden {c['table']} {c['level']}: {got}")
    notes["published"] = {"newcombe_cases": len(ref["newcombe_hybrid_score"]["cases"]), "icc1": r["estimate"],
                          "newcombe_paired_table3": len(pr["table3"]), "newcombe_paired_exact_limits": exact}


def hand():
    d = [0.3, -0.1, 0.5, 0.2, 0.0, 0.4, 0.7, -0.2, 0.0, 0.5]
    r = keep(S.hodges_lehmann(d, resamples=R))
    walsh = [(d[i] + d[j]) / 2 for i in range(len(d)) for j in range(i, len(d))]
    check(near(r["estimate"], h_median(walsh)) and r["zeros"] == 2, f"paired Hodges-Lehmann: {r}")
    x, y = [3.1, 2.4, 5.0, 4.2], [1.0, 2.2, 3.5]
    r = keep(S.hodges_lehmann_two_sample(x, y, resamples=R))
    check(near(r["estimate"], h_median([a - b for a in x for b in y])), f"two-sample Hodges-Lehmann: {r}")
    r = keep(S.rank_biserial_row(d, resamples=R))
    check(near(r["estimate"], h_rank_biserial(d)) and r["zeros"] == 2, f"rank-biserial: {r}")
    # MG-1129: Newcombe 1998 paired method 8 (plain phi) and method 10 (numerator max(ad - bc - n/2, 0) when ad > bc);
    # the last four tables give different phi, so a method 8/10 swap fails here.
    for a, b, c, dd in ((10, 8, 3, 20), (5, 0, 0, 5), (0, 4, 1, 7), (20, 12, 2, 16), (35, 14, 0, 1), (1, 98, 0, 1),
                        (27, 0, 0, 27)):
        n = a + b + c + dd
        p1, p2 = (a + b) / n, (a + c) / n
        l1, u1 = h_wilson(a + b, n)
        l2, u2 = h_wilson(a + c, n)
        den = (a + b) * (c + dd) * (a + c) * (b + dd)
        top = a * dd - b * c
        top10 = max(top - n / 2, 0) if top > 0 else top
        r8, r10 = keep(S.paired_risk_difference(a, b, c, dd)), keep(S.paired_risk_difference_m10(a, b, c, dd))
        for f, r, num in (("method 8", r8, top), ("method 10", r10, top10)):
            phi = num / math.sqrt(den) if den else 0.0
            lo = p1 - p2 - math.sqrt(max(0, (p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2))
            hi = p1 - p2 + math.sqrt(max(0, (u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2))
            check(near(r["estimate"], p1 - p2) and near(r["phi"], phi) and near(r["interval"][0], max(-1, lo)) and
                  near(r["interval"][1], min(1, hi)), f"paired Newcombe {f} {(a, b, c, dd)}: {r}")
    for k, n in ((3, 14), (10, 14), (81, 263)):
        lo, hi = S.clopper_pearson(k, n)
        check(abs(h_tail_ge(k, n, lo) - 0.025) < 1e-9 and abs(1 - h_tail_ge(k + 1, n, hi) - 0.025) < 1e-9,
              f"Clopper-Pearson {k}/{n} tails: {lo} {hi}")
    check(near(S.clopper_pearson(0, 20)[1], 1 - 0.025 ** (1 / 20)) and
          near(S.clopper_pearson(20, 20)[0], 0.025 ** (1 / 20)), "Clopper-Pearson closed forms at k = 0 and k = n")
    r = keep(S.mcnemar_odds_ratio(10, 4))
    lo, hi = S.clopper_pearson(10, 14)
    check(near(r["estimate"], 2.5) and near(r["interval"][0], lo / (1 - lo)) and near(r["interval"][1], hi / (1 - hi)),
          f"McNemar odds ratio: {r}")
    xs, ys = [1, 2, 3, 4, 5, 6, 7, 8], [2, 1, 4, 3, 6, 5, 8, 8]
    r = keep(S.kendall_row(xs, ys, resamples=R))
    check(near(r["estimate"], h_kendall(xs, ys)), f"Kendall tau-b: {r}")
    r = keep(S.spearman_row(xs, ys, resamples=R))
    old = S.spearman_bootstrap_ci(xs, ys, resamples=R)
    check(r["interval"] == [old["low"], old["high"]] and r["undefined"] == old["undefined"],
          "Spearman row interval differs from spearman_bootstrap_ci (one resampling routine)")
    old = S.bootstrap_rank_biserial(d, resamples=R)
    rb = S.rank_biserial_row(d, resamples=R)
    check(rb["interval"] == [old["low"], old["high"]], "rank-biserial row interval differs from bootstrap_rank_biserial")
    g = [[3.0, 4.0, 5.0], [6.0, 7.0], [2.0, 2.5, 3.0, 4.0], [5.0, 5.5]]
    r = keep(S.icc1(g, resamples=R))
    check(near(r["estimate"], h_icc1(g)), f"unbalanced ICC(1): {r}")
    notes["hand"] = "Hodges-Lehmann (paired, two-sample), rank-biserial, paired Newcombe x3, Clopper-Pearson x5, " \
                    "McNemar OR, Kendall, Spearman, unbalanced ICC(1)"


def clustered():
    cl = [[float(i)] * 10 for i in range(8)]
    flat = [x for c in cl for x in c]
    a = keep(S.cluster_bootstrap_ci(cl, resamples=R))
    b = keep(S.percentile_bootstrap_ci(flat, resamples=R))
    wa, wb = a["interval"][1] - a["interval"][0], b["interval"][1] - b["interval"][0]
    check(wa > wb and a["n_units"] == 80 and a["n_clusters"] == 8 and b["n_clusters"] == 80,
          f"clustered interval {a['interval']} not wider than case-level {b['interval']}")
    u = [0.3, -0.1, 0.5, 0.2, 0.0, 0.4, 0.7, -0.2]
    one = S.cluster_bootstrap_ci([[x] for x in u], resamples=R)
    check(one["interval"] == S.percentile_bootstrap_ci(u, resamples=R)["interval"],
          "one unit per cluster differs from the case-level interval")
    r = keep(S.rank_biserial_row(None, clusters=[[0.0, 0.2], [0.1, 0.0, -0.3], [0.4]], resamples=R))
    check(r["zeros"] == 2 and r["method"] == "cluster_bootstrap_ci" and r["n_clusters"] == 3,
          f"clustered rank-biserial: {r}")
    notes["clustered"] = {"clustered_width": wa, "case_level_width": wb}


def sensitivity_and_edges():
    r = keep(S.bca_ci([0.3, -0.1, 0.5, 0.2, 0.0, 0.4, 0.7, -0.2], resamples=R))
    check(r["method"] == "bca_ci (sensitivity only)" and "bias" in r and "acceleration" in r and
          r["interval"][0] <= r["estimate"] <= r["interval"][1], f"BCa row: {r}")
    entries, _ = freeze.load(ROOT)
    named = [e.id for e in entries.values() for m in e.methods if m.startswith("bca") or "newcombe" in m]
    check(not named, f"entries naming BCa or a Newcombe interval as a method: {named}")
    e = keep(S.percentile_bootstrap_ci([], resamples=R))
    check(math.isnan(e["estimate"]) and e["n_units"] == 0 and e.get("reason"), f"no units: {e}")
    z = keep(S.rank_biserial_row([0.0, 0.0, 0.0], resamples=R))
    check(z["estimate"] == 0.0 and z["zeros"] == 3 and z["interval"] == [0.0, 0.0], f"all zeros: {z}")
    m = keep(S.mcnemar_odds_ratio(0, 0))
    check(math.isnan(m["estimate"]) and m.get("reason"), f"b = c = 0: {m}")
    m = keep(S.mcnemar_odds_ratio(5, 0))
    check(math.isinf(m["estimate"]) and math.isinf(m["interval"][1]), f"c = 0: {m}")
    m = keep(S.mcnemar_odds_ratio(0, 5))
    check(m["estimate"] == 0.0 and m["interval"][0] == 0.0, f"b = 0: {m}")
    c = keep(S.spearman_row([1, 2, 3], [5, 5, 6], resamples=R))
    check(c["undefined"] > 0, f"constant side resamples not counted: {c}")
    i = keep(S.icc1([[1.0, 2.0]], resamples=R))
    check(math.isnan(i["estimate"]) and i.get("reason"), f"ICC(1) with one cluster: {i}")
    neg = keep(S.icc1([[1.0, 9.0], [2.0, 8.0], [1.5, 8.5]], resamples=R))
    check(neg["estimate"] < 0, f"negative ICC(1) truncated: {neg}")
    for f in (S.percentile_bootstrap_ci, S.cluster_bootstrap_ci, S.bca_ci, S.hodges_lehmann, S.rank_biserial_row,
              S.spearman_row, S.kendall_row, S.icc1, S.hodges_lehmann_two_sample):
        p = inspect.signature(f).parameters
        check(p["resamples"].default == 10000 and p["seed"].default == 20261203 and p["level"].default == 0.95,
              f"{f.__name__} defaults")


def fields():
    bad = [r.get("effect") for r in rows if any(k not in r for k in FIELDS)]
    check(not bad, f"rows without the eight fields: {bad}")
    rb = [r for r in rows if r["effect"] == "rank_biserial"]
    check(rb and all(isinstance(r["zeros"], int) for r in rb), "a rank-biserial row without its zero count")
    notes["rows"] = len(rows)


def main(argv):
    for step in (published, hand, clustered, sensitivity_and_edges, fields):
        step()
    if "--evidence" in argv:
        ev = Path(argv[argv.index("--evidence") + 1])
        ev.parent.mkdir(parents=True, exist_ok=True)
        ev.write_text(json.dumps({"schema": "midigenesis.r6.effects_selftest.v1", "notes": notes,
                                  "failures": failures}, indent=2, default=str) + "\n", encoding="utf-8")
    if failures:
        print(f"r6_stats_effects: {len(failures)} failure(s)")
        return 1
    print(f"r6_stats_effects: OK ({notes['rows']} rows checked)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
