"""E32 near-duplicate guard calibration and album duplicate rate (MG-792, R6-105): registered analysis, run by
run_experiment.py.

Part 1: for each of the 24 R6-004 songs, 10 planted copies (5 types x 2 seeds, `studio lab plant`) go into one album
with the original (`studio album create`, `album add-track --song`), and `studio album duplicates` (the MG-746 guard)
measures every (original, copy) pair. Intended-reuse negatives (100 per fold, songs sharing only a declared bible motif)
and unrelated negatives come from the frozen pair fixture, one album per pair. A pair's score is the largest ratio of a
guard value to its provisional threshold (whole-song resemblance, largest track-span value), so one scale factor k
moves every threshold at once and k = 1 is the shipped guard (spec Clarifications Q3). On each E04 fold the smallest k
whose intended-reuse false-flag share is <= 0.05 is frozen and applied to the other fold (2-fold cross-fit).
Primary: mean per-song recall over the 24 test songs, one-sided cluster_mean_t against 0.8 (raw p; Holm runs once in
R6-090, family C18-R4). Part 2: E31 arm-A album briefs x 3 seeds through `studio auto album` with the guard off and on,
flagged pairs per album, paired exact Wilcoxon and Hodges-Lehmann (secondary, raw p).

Before any other call the studio catalog and the frozen fixtures are checked (ROUTE); anything missing refuses the run
(`not_run`, a blocker) with every missing item named. Rules: specs/792-mg-792-e32-near-duplicate-guard-calibration-
and-album-d/ (spec.md, plan.md, contracts/e32-analysis.md).
"""
import json
import math
import random

import stats

# Chore C35 (C13 rule, docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1 table;
# the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered (mixed under M-2).
RAW_TABLE_NOT_REPRESENTABLE = (
    "the registered primary (mean per-song recall against 0.8, one-sided cluster-level t test) is a level against a "
    "fixed value, not a signed paired difference, and no single reference reproduces it"
)

SONG_DIR = "tests/fixtures/r6/main/songs"
SONGS = [f"main-{n:02d}" for n in range(1, 25)]
TYPES = ["exact", "transpose", "re_rhythm", "inner_voice", "section_transplant"]
PLANT_SEEDS = [20261203, 20261204]
ALBUM_SEEDS = [20261203, 20261204, 20261205]
POSITIVE_ALBUM = "tests/r6/autonomy/album_duplicates/fixtures/album-dup.json"  # the MG-746 album file
REUSE_PAIRS = "tests/fixtures/r6/album-reuse/pairs.json"   # frozen intended-reuse and unrelated pairs (route item)
ALBUM_BRIEFS = "tests/fixtures/r6/album-briefs"           # E31 arm-A album briefs, *.json (route item)
RELATED = [("main-02", "main-03"), ("main-13", "main-15")]  # related by construction (deviation log 2026-12-06)
MU, D_MDE, FOLD_SEED = 0.8, 0.52, 20261203
REUSE_RATE, FALSE_FLAG_UPPER, AUC_LIMIT = 0.05, 0.1, 0.6
RESAMPLES = stats.BOOTSTRAP_RESAMPLES  # a test may lower it


def folds():
    """The E04 folds: random.Random(20261203).shuffle of main-01..main-24, first 12 = fold A."""
    songs = list(SONGS)
    random.Random(FOLD_SEED).shuffle(songs)
    return {"A": sorted(songs[:12]), "B": sorted(songs[12:])}


def related(a, b):
    return tuple(sorted((a, b))) in RELATED


# ------------------------------------------------------------------------------------------------ route (FR-002)
def catalog_commands(catalog):
    return {c.get("id"): ((c.get("params_schema") or {}).get("properties") or {})
            for c in ((catalog or {}).get("result") or {}).get("commands", [])}


def route_missing(catalog, root):
    """Every studio step or frozen fixture the run needs and does not have, as readable items (empty = complete)."""
    cmds, missing = catalog_commands(catalog), []
    enum = ((cmds.get("lab plant") or {}).get("transform") or {}).get("enum") or []
    if "lab plant" not in cmds:
        missing.append("lab plant")
    else:
        missing += [f"lab plant --transform {t}" for t in TYPES if t not in enum]
    for cid, param in (("album create", "file"), ("album add-track", "song"), ("album duplicates", None),
                       ("auto album", "guard")):
        if cid not in cmds:
            missing.append(cid)
        elif param and param not in cmds[cid]:
            missing.append(f"{cid} --{param.replace('_', '-')}")
    if not (root / REUSE_PAIRS).is_file():
        missing.append(f"fixture {REUSE_PAIRS}")
    if not sorted((root / ALBUM_BRIEFS).glob("*.json")):
        missing.append(f"fixture {ALBUM_BRIEFS}/*.json")
    return missing


# ------------------------------------------------------------------------------------------------ studio calls
def call(ctx, unit, args):
    """One studio call; a timeout, crash or refusal is a technical exclusion of `unit` (FR-008)."""
    code, env = ctx.studio("release", "midigenesis_ws", args)
    if code is None or not 0 <= code <= 10:
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return None
    if code != 0:
        ctx.exclude(unit, f"refused exit {code} {((env or {}).get('error') or {}).get('code')}")
        return None
    return (env or {}).get("result") or {}


def album(ctx, unit, project, album_file, tracks):
    """Create an album from `album_file`, add each (id, song file), return the guard report or None."""
    if call(ctx, unit, ["album", "create", "--project", str(project), "--file", str(album_file)]) is None:
        return None
    for tid, song in tracks:
        if call(ctx, unit, ["album", "add-track", "--project", str(project), "--song", str(song), "--id", tid]) is None:
            return None
    r = call(ctx, unit, ["album", "duplicates", "--project", str(project)])
    return None if r is None else r.get("report") or {}


def pair_entry(report, a, b):
    for p in report.get("pairs") or []:
        if {p.get("a"), p.get("b")} == {a, b}:
            return p
    return None


def ratios(report, pair):
    """Value / provisional threshold for each representation: whole `resemblance` and `span_max` (null skipped)."""
    th = {t.get("representation"): t for t in report.get("thresholds") or []}
    out = {}
    for w in pair.get("whole") or []:
        r = w.get("representation")
        t = (th.get(r) or {}).get("whole")
        if t and w.get("resemblance") is not None:
            out[f"{r}.whole"] = w["resemblance"] / t
    for r, v in (pair.get("span_max") or {}).items():
        t = (th.get(r) or {}).get("span")
        if t and v is not None:
            out[f"{r}.span"] = v / t
    return out


def scored(report, a, b, base):
    """A pair record from the guard report, or the record marked excluded when the guard did not measure it."""
    p = pair_entry(report or {}, a, b) if report is not None else None
    if p is None or a in (report or {}).get("not_measured", []) or b in (report or {}).get("not_measured", []):
        return dict(base, excluded="pair not measured by the guard", score=None)
    rs = ratios(report, p)
    ref = p.get("reference") or {}
    fp = p.get("fingerprint")
    return dict(base, excluded=None, ratios=rs, score=max(rs.values()) if rs else 0.0,
                reference=any((ref.get(k) or {}).get("outcome", "clear") != "clear" for k in ("a_vs_b", "b_vs_a")),
                fingerprint=fp.get("flagged") if isinstance(fp, dict) and "flagged" in fp else None)


def build_pairs(ctx, root, fold_of):
    work = ctx.out_dir / "work"
    pairs = []
    for song in SONGS:
        src = root / SONG_DIR / f"{song}.mgl"
        copies = []
        for t in TYPES:
            for seed in PLANT_SEEDS:
                cid = f"{t.replace('_', '-')}-{seed}"
                out = work / "plant" / song / f"{cid}.mgproj"
                out.parent.mkdir(parents=True, exist_ok=True)
                unit = f"{song}|{t}|{seed}"
                r = call(ctx, unit, ["lab", "plant", "--song", str(src), "--transform", t, "--level", "1",
                                     "--seed", str(seed), "--out", str(out)])
                if r is not None:
                    copies.append((cid, out, t, seed))
                else:
                    pairs.append({"id": unit, "kind": "positive", "song": song, "fold": fold_of[song], "type": t,
                                  "seed": seed, "excluded": "plant failed", "score": None})
        report = album(ctx, f"{song}|album", work / "albums" / song, root / POSITIVE_ALBUM,
                       [("orig", src)] + [(c[0], c[1]) for c in copies])
        for cid, _, t, seed in copies:
            pairs.append(scored(report, "orig", cid, {"id": f"{song}|{t}|{seed}", "kind": "positive", "song": song,
                                                      "fold": fold_of[song], "type": t, "seed": seed}))
    fixture = json.loads((root / REUSE_PAIRS).read_text(encoding="utf-8"))
    for g in fixture.get("pairs", []):
        a, b, kind = g["a"], g["b"], g["kind"]  # kind: reuse | unrelated
        if related(song_of(a), song_of(b)) or fold_of.get(song_of(a)) is None:
            continue  # never a negative (FR-009); a pair outside the 24 songs is not part of E32
        report = album(ctx, f"{g['id']}|album", work / "albums" / g["id"], root / g["album"],
                       [("a", root / a), ("b", root / b)])
        pairs.append(scored(report, "a", "b", {"id": g["id"], "kind": kind, "song": song_of(a),
                                               "fold": fold_of[song_of(a)]}))
    return pairs


def song_of(rel):
    """The R6-004 song a fixture file belongs to (its file name up to the first '.'), e.g. main-04.reuse.mgl."""
    return rel.replace("\\", "/").rsplit("/", 1)[-1].split(".", 1)[0]


# ------------------------------------------------------------------------------------------------ statistics
def calibrate(pairs, fold):
    """Smallest k with reuse false-flag share <= 0.05 on `fold` (scores of that fold only); None when impossible."""
    pos = [p["score"] for p in pairs if p["fold"] == fold and p["kind"] == "positive" and p["score"] is not None]
    neg = [p["score"] for p in pairs if p["fold"] == fold and p["kind"] == "reuse" and p["score"] is not None]
    if not pos or not neg:
        return {"fold": fold, "k": None, "reason": f"fold {fold} lacks positives or intended-reuse negatives"}
    for k in sorted(set(pos + neg)) + [math.inf]:
        flags = sum(s >= k for s in neg)
        if flags / len(neg) <= REUSE_RATE:
            return {"fold": fold, "k": k, "reuse_flags": flags, "reuse_n": len(neg),
                    "recall_calibration": sum(s >= k for s in pos) / len(pos), "candidates": len(set(pos + neg)) + 1}
    raise AssertionError("unreachable: k = inf flags nothing")


def rate(k, n):
    lo, hi = stats.wilson(k, n) if n else (None, None)
    return {"k": k, "n": n, "rate": k / n if n else None, "wilson": [lo, hi] if n else None}


def t_interval(vals, level=0.95):
    """mean +/- t(df) sd / sqrt(n): the interval of the cluster_mean_t test (one value per song)."""
    n = len(vals)
    m = sum(vals) / n
    sd = math.sqrt(sum((v - m) ** 2 for v in vals) / (n - 1))
    lo, hi = 0.0, 100.0
    for _ in range(200):  # t quantile by bisection on the upper tail
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if stats.t_sf(mid, n - 1) > (1 - level) / 2 else (lo, mid)
    h = (lo + hi) / 2 * sd / math.sqrt(n)
    return [m - h, m + h], sd


def primary_p(per_song):
    vals = list(per_song.values())
    if len(set(vals)) == 1:  # no between-song variation: the limit of the t test (as E04)
        return (0.0 if vals[0] > MU else 1.0), f"all {len(vals)} per-song recalls equal {vals[0]}: limit p used"
    t = stats.cluster_mean_t([[v] for v in vals], MU)
    return t.get("p_greater"), t.get("reason")


def part2(ctx, root):
    """Flagged near-duplicate pairs per album brief (seed mean), guard off and on; None for a failed album run."""
    work, rows = ctx.out_dir / "work" / "auto", []
    for brief in sorted((root / ALBUM_BRIEFS).glob("*.json")):
        for guard in ("off", "on"):
            for seed in ALBUM_SEEDS:
                unit = f"{brief.stem}|{guard}|{seed}"
                project = work / brief.stem / guard / str(seed)
                r = call(ctx, unit, ["auto", "album", "--project", str(project), "--album-brief", str(brief),
                                     "--provider", "offline", "--seed", str(seed), "--guard", guard])
                d = None if r is None else call(ctx, unit + "|duplicates", ["album", "duplicates", "--project",
                                                                            str(project)])
                rows.append({"brief": brief.stem, "guard": guard, "seed": seed,
                             "flagged": None if d is None else sum(p.get("verdict") == "flagged"
                                                                   for p in (d.get("report") or {}).get("pairs") or [])})
    return rows


def part2_summary(rows):
    means = {}
    for g in ("off", "on"):
        for brief in sorted({r["brief"] for r in rows}):
            v = [r["flagged"] for r in rows if r["brief"] == brief and r["guard"] == g and r["flagged"] is not None]
            means.setdefault(brief, {})[g] = sum(v) / len(v) if v else None
    paired = {b: m for b, m in means.items() if m.get("off") is not None and m.get("on") is not None}
    diffs = [paired[b]["on"] - paired[b]["off"] for b in sorted(paired)]
    out = {"per_brief": means, "paired_briefs": len(diffs),
           "excluded_runs": sum(r["flagged"] is None for r in rows),
           "arm_c": {"status": "not_estimable", "reason": "arm C albums are E31's (no studio step builds them here)"}}
    if len(diffs) < 2:
        return out, None
    w = stats.wilcoxon_signed_rank(diffs)
    hl = stats.hodges_lehmann(diffs, resamples=RESAMPLES)
    out["hodges_lehmann_on_minus_off"] = {"estimate": hl["estimate"], "interval": hl["interval"], "zeros": hl["zeros"]}
    return out, {"id": "E32.secondary.album_dup_guard_on_vs_off", "metric": "flagged pairs per album, on minus off",
                 "method": "wilcoxon_signed_rank_exact two-sided; hodges_lehmann", "n": len(diffs),
                 "estimate": hl["estimate"], "interval": hl["interval"], "p_raw": w["p_two_sided"]}


def not_estimable(reason, pairs, **extra):
    cov = [{"unit": p["id"], "status": "excluded" if p.get("excluded") else "observed"} for p in pairs] or \
          [{"unit": "all", "status": "not_observed"}]
    return dict({"outcome": "not_estimable", "reason": reason, "coverage": cov}, **extra)


# ------------------------------------------------------------------------------------------------ registered analysis
def analyze(ctx):
    root = ctx.root
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    missing = route_missing(catalog if code == 0 else None, root)
    if missing:
        ctx.check("route", "refused", "; ".join(missing))
        return {"outcome": "not_run", "reason": "route_missing: " + "; ".join(missing)}
    ctx.check("route", "passed", "studio steps and fixtures present")
    fd = folds()
    fold_of = {s: f for f, songs in fd.items() for s in songs}
    pairs = build_pairs(ctx, root, fold_of)
    rows = part2(ctx, root)
    return grade(pairs, rows, fd)


def grade(pairs, rows, fd):
    """Calibration, cross-fit, primary, secondaries and outcome from measured pairs and album rows (no studio call)."""
    live = [p for p in pairs if not p.get("excluded")]
    excluded = [{"unit": p["id"], "reason": p["excluded"]} for p in pairs if p.get("excluded")]
    th = {"A": calibrate(live, "A"), "B": calibrate(live, "B")}
    secondary = {"folds": fd, "thresholds": th, "excluded": excluded,
                 "related_by_construction": [list(r) for r in RELATED]}
    if th["A"]["k"] is None or th["B"]["k"] is None:
        bad = th["A"] if th["A"]["k"] is None else th["B"]
        return not_estimable(bad["reason"], pairs, secondary=secondary)
    other = {"A": "B", "B": "A"}

    def flag(p):
        return p["score"] >= th[other[p["fold"]]]["k"]

    pos = [p for p in live if p["kind"] == "positive"]
    by_song = {}
    for p in pos:
        by_song.setdefault(p["song"], []).append(1.0 if flag(p) else 0.0)
    per_song = {s: sum(v) / len(v) for s, v in sorted(by_song.items())}
    secondary["songs_without_positives"] = [s for s in SONGS if s not in per_song]
    if len(per_song) < 2:
        return not_estimable(f"{len(per_song)} song(s) with a measured recall", pairs, secondary=secondary)
    reuse = [p for p in live if p["kind"] == "reuse"]
    unrelated = [p for p in live if p["kind"] == "unrelated"]
    ff = rate(sum(flag(p) for p in reuse), len(reuse))
    secondary["false_flag_reuse"] = ff
    secondary["false_flag_unrelated"] = rate(sum(flag(p) for p in unrelated), len(unrelated))
    by_type = {t: rate(sum(flag(p) for p in pos if p["type"] == t), sum(1 for p in pos if p["type"] == t))
               for t in TYPES}
    secondary["recall_by_type"] = by_type
    secs = []
    for det in ("reference", "fingerprint"):
        rows_d = [p for p in pos if p.get(det) is not None]
        if not rows_d:
            secondary[f"{det}_detector"] = {"status": "not_estimable", "reason": f"the guard report carries no {det} "
                                            "verdict for the positives"}
            continue
        b = sum(flag(p) and not p[det] for p in rows_d)
        c = sum(p[det] and not flag(p) for p in rows_d)
        secondary[f"{det}_detector"] = {"recall": rate(sum(bool(p[det]) for p in rows_d), len(rows_d)),
                                        "guard_only": b, "detector_only": c}
        secs.append({"id": f"E32.secondary.mcnemar_guard_vs_{det}", "metric": f"recall, guard vs {det} detector",
                     "method": "exact_mcnemar two-sided", "n": len(rows_d), "estimate": (b - c) / len(rows_d),
                     "p_raw": stats.mcnemar_exact(b, c)})
    auc = stats.auc_mann_whitney([p["score"] for p in pos], [p["score"] for p in reuse])
    secondary["rt_c18_1"] = {"auc_near_duplicate_vs_shared_bible": auc, "limit": AUC_LIMIT,
                             "upheld": None if math.isnan(auc) else auc <= AUC_LIMIT,
                             "method": "mann_whitney_auc on the pair score"}
    alb, sec2 = part2_summary(rows)
    secondary["album_loop"] = alb
    if sec2:
        secs.append(sec2)
    vals = list(per_song.values())
    est = sum(vals) / len(vals)
    p, note = primary_p(per_song)
    sign = stats.sign_test([v - MU for v in vals])
    secs.append({"id": "E32.secondary.sign_test_recall_above_0_8", "metric": "per-song recall above 0.8 (sign test)",
                 "method": "sign_test one-sided greater, zeros dropped", "n": sign["n"],
                 "estimate": sign["positive"], "p_raw": sign["p_greater"]})
    if p is None or (isinstance(p, float) and math.isnan(p)):  # fallback (FR-005): the t test gave no p
        p, note = sign["p_greater"], f"sign-test fallback: {note}"
    interval, sd = t_interval(vals)
    ff_upper = ff["wilson"][1] if ff["n"] else None
    missed = [t for t, r in by_type.items() if r["n"] and r["k"] == 0]
    support = p < 0.05 and est > MU and ff_upper is not None and ff_upper <= FALSE_FLAG_UPPER
    contrary = bool(missed) or (ff["rate"] is not None and ff["rate"] > FALSE_FLAG_UPPER)
    outcome = "support" if support else "contrary" if contrary else "null"
    res = {"outcome": outcome,
           "primary": {"metric": "mean per-song recall of the frozen guard on planted near-duplicates (cross-fit)",
                       "estimate": est, "interval": interval, "interval_method": "cluster_mean_t (t interval)",
                       "n": len(vals), "p_raw": p, "test": "cluster_mean_t one-sided (H1: mean per-song recall > 0.8)",
                       "mu": MU, "support_raw": support, "false_flag_upper": ff_upper,
                       "mde": D_MDE * sd, "mde_rule": "d 0.52 x per-song SD (recall units)", "per_song": per_song,
                       "thresholds": {f: th[f]["k"] for f in th}, "missed_types": missed},
           "secondary": secondary, "secondaries": secs}
    if note:
        res["primary"]["note"] = note
    if outcome == "contrary":
        res["reason"] = "; ".join(([f"no test copy found of type {', '.join(missed)}"] if missed else []) +
                                  ([f"intended-reuse false-flag rate {ff['rate']:.4f} above 0.1"]
                                   if ff["rate"] is not None and ff["rate"] > FALSE_FLAG_UPPER else []))
    elif support and missed:
        res["notes"] = f"support predicate holds; types with recall 0: {', '.join(missed)}"
    return res
