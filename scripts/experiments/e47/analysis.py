"""E47 critique counterfactual fault recall (MG-803, R6-163): registered analysis, run by run_experiment.py.

For each of the 24 R6-004 songs one `studio critique counterfactual` call (MG-748) plants the six R6-161 fault classes
at sizes 2 and 8 and scores six arms on each faulted/original pair: the independent critic at 0.10, 0.15 and 0.25, the
guard-fact detector, the diagnosis tool and the mock commentary. Labels come from construction.

Primary: per song, recall of critic@0.15 over its scored pairs minus the song's random-locator expectation over the
same pairs; one one-sided exact Wilcoxon signed-rank test over the song differences (the sign test when the runner
refuses it), Hodges-Lehmann shift with a song-resampling percentile bootstrap 95% interval. Holm over family C04-R3
is applied once in R6-090; this entry records its raw p. Secondaries (exploratory BH family E47.secondary.*) never
move a claim. The fault-to-metric mapping is pinned in tests/r6/e47/frozen-mapping.json.
"""
import json
import math
import re

import stats

SONGS = [f"main-{n:02d}" for n in range(1, 25)]
SONG_DIR = "tests/fixtures/r6/main/songs"
CLASSES = ["register_collision", "off_key_notes", "leap_insertion", "density_spike", "flattened_velocity",
           "bass_non_chord_tones"]
SIZES = [2, 8]
ARMS = ["critic@0.10", "critic@0.15", "critic@0.25", "guard", "diagnose", "mock"]
PRIMARY = "critic@0.15"
RESAMPLES, BOOT_SEED = 10000, 20261203
ALPHA, RT_C05_1_BAR, BH_Q = 0.05, 0.25, 0.05
MAPPING_PIN = "tests/r6/e47/frozen-mapping.json"
P_KEY = re.compile(r"p|p_\w+|\w+_p")  # p-value names: the runner records the primary's p_raw only (MG-709)
DEVIATIONS = [
    "E47 random-locator baseline: the exact expectation per pair (share of the song's bar-and-track places the planted "
    "window covers, from the MG-748 harness) instead of 1,000 permutations; the permutations estimate this value, so "
    "the primary is unchanged in expectation and free of permutation noise (lead decision D1, MG-803 plan).",
]


def clean(x):
    """Undefined values as null: run files are strict JSON."""
    if isinstance(x, float) and x != x:
        return None
    if isinstance(x, dict):
        return {k: clean(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [clean(v) for v in x]
    return x


def rate(k, n):
    lo, hi = stats.wilson(k, n)
    return {"k": k, "n": n, "rate": k / n if n else None, "ci": [lo, hi]}


def wilcoxon_mde(diffs):
    """Standardised one-sided shift detectable with 80% power at alpha 0.05 (Wilcoxon ARE 3/pi), and in recall points."""
    n = len(diffs)
    if n < 2:
        return None, "not_applicable: fewer than two song differences"
    d = (1.6448536269514722 + 0.8416212335729143) / math.sqrt(n * 3.0 / math.pi)
    m = sum(diffs) / n
    sd = math.sqrt(sum((x - m) ** 2 for x in diffs) / (n - 1))
    return d * sd, (f"recall points (d = {d:.3f} SD of the song differences, SD {sd:.4f}; Wilcoxon ARE 3/pi, "
                    f"80% power, one-sided alpha 0.05)")


def counterfactual(ctx, song, seed):
    args = ["critique", "counterfactual", "--input", str(ctx.root / SONG_DIR / f"{song}.mgl"), "--song-id", song,
            "--seed", str(seed), "--classes", ",".join(CLASSES), "--sizes", ",".join(map(str, SIZES)),
            "--arms", ",".join(ARMS), "--json"]
    code, env = ctx.studio("release", "midigenesis_ws", args)
    if code is None or env is None:
        ctx.exclude(song, "timeout" if code is None else f"crash exit {code}")
        return None, "excluded"
    if code != 0 or not env.get("ok"):
        err = (env.get("error") or {}).get("code") or f"exit {code}"
        ctx.exclude(song, f"refused {err}")
        return None, f"refused {err}"
    return env.get("result") or {}, "observed"


def raw_table(ctx, songs, differences, seed):
    """C13: E39's raw table of the primary: per song, recall at 0.15 minus the random-locator expectation at the one
    seed (aggregation skipped); a song whose counterfactual call failed is a technical failure, a song without a
    scored pair null."""
    ran, diff = {s for s, _ in songs}, {d["song"]: d["difference"] for d in differences}
    rows = [stats.raw_row(s, "random_locator", diff.get(s), seed, s in ran) for s in SONGS]
    stats.write_raw_table(ctx.out_dir, rows, "random_locator", skipped=["aggregation"])


def analyze(ctx):
    return clean(scored_result(ctx))


def scored_result(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    if "critique counterfactual" not in ids:
        ctx.check("counterfactual_command", "missing", "no studio critique counterfactual in this build (MG-748)")
        return {"outcome": "not_estimable", "reason": "no `studio critique counterfactual` (MG-748) in this build",
                "coverage": [{"unit": "all songs", "status": "no_counterfactual_command"}]}
    pin = json.loads((ctx.root / MAPPING_PIN).read_text(encoding="utf-8"))
    seed = ctx.seeds[0] if ctx.seeds else BOOT_SEED
    songs, coverage, mapping_seen = [], [], set()
    for song in SONGS:
        res, status = counterfactual(ctx, song, seed)
        if res is None:
            coverage.append({"unit": song, "status": status})
            continue
        mapping_seen.add(res.get("mapping_sha256"))
        skipped = {}
        for p in res.get("pairs") or []:
            if p.get("status") != "scored":
                skipped[p.get("reason") or "unknown"] = skipped.get(p.get("reason") or "unknown", 0) + 1
        coverage.append({"unit": song, "status": status, "pairs": len(res.get("pairs") or []),
                         "skipped": sum(skipped.values()), "skip_reasons": skipped})
        songs.append((song, res))
    if mapping_seen - {pin["sha256"]}:
        return {"outcome": "not_estimable", "reason": f"the product's mapping sha256 differs from {MAPPING_PIN}",
                "mapping_sha256": sorted(m or "" for m in mapping_seen), "coverage": coverage}

    # per-pair rows: (song, class, size, {arm: arm result})
    rows = [(song, p["class"], p["size"], p.get("arms") or {}) for song, res in songs for p in res.get("pairs") or []
            if p.get("status") == "scored"]
    differences = []
    for song, _ in songs:
        prim = [a[PRIMARY] for s, _, _, a in rows if s == song and (a.get(PRIMARY) or {}).get("status") == "scored"]
        if not prim:
            ctx.log(f"{song}: no scored pair at {PRIMARY}; not in the primary (construction, not a metric value)")
            continue
        k = sum(1 for a in prim if a["mentioned"])
        base = sum(a["baseline"] for a in prim) / len(prim)
        differences.append({"song": song, "pairs": len(prim), "mentioned": k, "recall": k / len(prim),
                            "baseline": base, "difference": k / len(prim) - base})
    raw_table(ctx, songs, differences, seed)
    if not differences:
        return {"outcome": "not_estimable", "reason": "no song has a scored pair", "coverage": coverage}

    diffs = [d["difference"] for d in differences]
    fallback = bool(getattr(ctx, "fallback_active", False))
    if fallback:
        t = stats.sign_test(diffs)
        test, p_raw = "sign_test", t["p_greater"]
    else:
        t = stats.wilcoxon_signed_rank(diffs)
        test, p_raw = "wilcoxon_signed_rank_exact", t["p_greater"]
    hl = stats.hodges_lehmann(diffs, resamples=RESAMPLES, seed=BOOT_SEED)
    shift, (lo, hi) = hl["estimate"], hl["interval"]
    m, m_unit = wilcoxon_mde(diffs)
    if p_raw < ALPHA and shift > 0:
        outcome = "support"
    elif shift < 0 and hi == hi and hi < 0:
        outcome = "contrary"
    else:
        outcome = "null"

    def arm_pairs(arm):
        return [(c, z, a[arm]) for _, c, z, a in rows if (a.get(arm) or {}).get("status") == "scored"]

    arms = {}
    for arm in ARMS:
        ps = [a for _, _, a in arm_pairs(arm)]
        k = sum(1 for a in ps if a["mentioned"])
        arms[arm] = {"recall": rate(k, len(ps)),
                     "persistence": rate(sum(1 for a in ps if a["mentioned"] and a["persisted"]), k),
                     "mean_baseline": sum(a["baseline"] for a in ps) / len(ps) if ps else None,
                     "points_away": rate(sum(1 for a in ps if a["points_away"]), len(ps)),
                     "label": "mock" if arm == "mock" else "offline"}
    # per-class exact binomial raw p against the class's mean baseline, one id each in the exploratory family
    # E47.secondary.*; the runner records raw p only, BH (q 0.05) over the family is applied in R6-090 (MG-709).
    per_class, secondaries = {}, []
    for cls in CLASSES:
        ps = [a for c, _, a in arm_pairs(PRIMARY) if c == cls]
        k = sum(1 for a in ps if a["mentioned"])
        base = sum(a["baseline"] for a in ps) / len(ps) if ps else None
        b = stats.binomial_exact(k, len(ps), base) if ps else {"p_greater": None}
        p = b["p_greater"] if b.get("p_greater") == b.get("p_greater") else None
        per_class[cls] = dict(rate(k, len(ps)), mean_baseline=base)
        secondaries.append({"id": f"E47.secondary.class.{cls}", "test": "exact_binomial (one-sided greater)",
                            "k": k, "n": len(ps), "baseline": base, "p_raw": p})
    per_size = {}
    for z in SIZES:
        ps = [a for _, s, a in arm_pairs(PRIMARY) if s == z]
        per_size[str(z)] = rate(sum(1 for a in ps if a["mentioned"]), len(ps))
    both = [(a["mock"]["mentioned"], a[PRIMARY]["mentioned"]) for _, _, _, a in rows
            if (a.get("mock") or {}).get("status") == "scored" and (a.get(PRIMARY) or {}).get("status") == "scored"]
    away = arms["diagnose"]["points_away"]
    secondary = {
        "per_class": per_class, "per_size": per_size, "persistence": arms[PRIMARY]["persistence"],
        "guard": arms["guard"]["recall"],
        "threshold_ablation": {a: arms[a]["recall"] for a in ("critic@0.10", "critic@0.15", "critic@0.25")},
        "mock_carry_through": rate(sum(1 for x, y in both if x == y), len(both)),
        "rt_c05_1": {"points_away": away, "bar": RT_C05_1_BAR,
                     "upheld": away["rate"] is not None and away["rate"] > RT_C05_1_BAR},
        "bh_family": f"E47.secondary.* exploratory (q {BH_Q}), applied to the raw p in R6-090; secondaries never "
                     "move a claim",
    }
    res = {"outcome": outcome,
           "primary": {"metric": f"per-song recall at threshold 0.15 minus the random-locator expectation "
                                 f"({len(differences)} songs)",
                       "estimate": shift, "interval": [lo, hi],
                       "interval_method": f"percentile bootstrap over songs ({RESAMPLES}, seed {BOOT_SEED})",
                       "p_raw": p_raw, "test": test, "sided": "one-sided greater", "n": len(differences),
                       "mde": m, "mde_unit": m_unit,
                       "test_detail": {k: v for k, v in t.items() if not P_KEY.fullmatch(str(k))}},
           "song_differences": differences, "arms": arms, "secondary": secondary, "secondaries": secondaries,
           "mapping_sha256": pin["sha256"], "seed": seed, "coverage": coverage, "cost_usd": 0.0,
           "persistence_note": "post-fix persistence (secondary) is read beside the outcome: E47's contrary consequence "
                               "also names a critic that keeps flagging fixed faults"}
    if outcome == "null":
        res["reason"] = "no location advantage distinguished at the stated MDE (margin: not declared)"
    return res
