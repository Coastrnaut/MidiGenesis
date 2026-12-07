"""E04 detector calibration (MG-770, R6-020): registered analysis, run by run_experiment.py.

672 planted cases (24 R6-004 songs x 7 transforms x 4 levels, frozen seeds) made with `studio lab plant`; each case
goes through `studio lab detect` (the R6-019 motif finder and the R6-016 development detector) and `studio screen`
(R6-008). 504 negatives (168 per source) run a case's level-1 motif against music that does not hold it. Primary: mean
per-song recall of the motif finder at the shipped threshold, one-sided cluster-level t test against 0.8 (raw p; Holm
once in R6-090, family C15-R2), song-cluster bootstrap interval. Secondaries carry estimates and intervals only.
Rules frozen in specs/770-mg-770-e04-detector-calibration-run/contracts/e04-cases.md.

Related by construction (copied from docs/lab/paper/v2/deviation-log.md, research/paper commit 2f4ad7b85): a negative
on one of these pairs is never an unrelated negative; false-positive rates leave them out (primary view) and add them
back (sensitivity view).
"""
import json
import math
import random
import shutil

import corpus
import stats

# C13 (amendment (h), docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1
# table; the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered.
RAW_TABLE_NOT_REPRESENTABLE = (
    "mean per-song recall tested against the fixed value 0.8 with a one-sided cluster-level t test; the "
    "estimate is a level (recall), not a signed paired difference, and the t test is not an E39 level"
)

RELATED_SOURCE = "research/paper 2f4ad7b85, docs/lab/paper/v2/deviation-log.md"
RELATED_BY_CONSTRUCTION = [("main-02", "main-03"), ("main-13", "main-15")]
SONGS = "tests/fixtures/r6/main/songs"
SEEDS = "tests/fixtures/r6/main/planted-transform-seeds.json"
GENRES = "tests/fixtures/mgl/genres"
ALL_SONGS = [f"main-{n:02d}" for n in range(1, 25)]
TRANSFORMS = ["transpose", "re_rhythm", "ornament", "inner_voice", "reharmonise", "fragment", "augment"]
DETECTORS = ["motif", "development", "screen"]
# A bounded development run narrows these three (never of record).
BRIEFS, USE_TRANSFORMS, LEVELS = list(ALL_SONGS), list(TRANSFORMS), [1, 2, 3, 4]
MU, D_MDE, FOLD_SEED = 0.8, 0.52, 20261203
RESAMPLES = stats.BOOTSTRAP_RESAMPLES  # 10,000 (seed 20261203); a test may lower it


def related(a, b):
    return tuple(sorted((a, b))) in RELATED_BY_CONSTRUCTION


def folds():
    songs = list(ALL_SONGS)
    random.Random(FOLD_SEED).shuffle(songs)
    return {"calibration": sorted(songs[:12]), "test": sorted(songs[12:]), "rule": "random.Random(20261203).shuffle"}


def negative_targets(root, song, t_index, mg286):
    """(source, id, file) for each negative source of song number s and transform index t; mg286 is a list or a
    reason string when that source is absent."""
    s = ALL_SONGS.index(song) + 1  # the song number
    other = ALL_SONGS[(s + t_index) % 24]  # song ((s + t) mod 24) + 1, never s itself (t + 1 is 1..7)
    genres = sorted((root / GENRES).glob("*.mgl"))
    out = [("a", other, root / SONGS / f"{other}.mgl"), ("b", genres[(7 * s + t_index) % 5].stem,
                                                          genres[(7 * s + t_index) % 5])]
    if isinstance(mg286, list) and mg286:
        rid, path = mg286[(7 * s + t_index) % len(mg286)]
        out.append(("c", rid, path))
    return out


def mg286_plans(root):
    missing = corpus.missing_local_sources(root)
    if missing:
        return "MG-286 evidence absent from this checkout: " + ", ".join(missing)
    recs = [r for r in corpus.load(root).records
            if str(r.get("source", "")).startswith("mg286") and r.get("plan_file") and r.get("plan_sha256_ok")]
    return [(r["id"], root / r["plan_file"]) for r in sorted(recs, key=lambda r: r["id"])] or "no accepted MG-286 plan"


# ------------------------------------------------------------------------------------------------- studio calls
def call(ctx, unit, args, refusals=None):
    """The result of one studio call, or None (excluded). A refusal (exit 1..10) is appended to `refusals` as
    (exit code, error code) when a list is given (chore C36: the refused plantings)."""
    code, env = ctx.studio("release", "midigenesis_ws", args)
    if code is None or not 0 <= code <= 10:
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return None
    if code != 0:
        err = ((env or {}).get('error') or {}).get('code')
        ctx.exclude(unit, f"refused exit {code} {err}")
        if refusals is not None:
            refusals.append((code, err))
        return None
    return (env or {}).get("result") or {}


def detect(ctx, unit, song_file, detector, labels):
    r = call(ctx, unit, ["lab", "detect", "--song", str(song_file), "--detector", detector, "--labels", str(labels)])
    if r is None:
        return None
    matches, occ = r.get("matches") or [], (r.get("report") or {}).get("occurrences") or []
    if len(matches) != len(occ) or any(m.get("bar") != o.get("bar") or bool(m.get("source")) != bool(o.get("source"))
                                          for m, o in zip(matches, occ)):
        ctx.exclude(unit, "adapter: matches and report.occurrences do not pair")
        return None
    return [dict(o, score=m.get("score", 0.0)) for m, o in zip(matches, occ)]


def screen(ctx, unit, folder, ref_song, ref_file, score_file):
    folder.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(ref_file, folder / "ref.mgl")
    (folder / "refs.json").write_text(json.dumps({"schema": "midigenesis.screen_references/1", "sources": [
        {"label": ref_song, "provenance": "original", "file": "ref.mgl"}]}), encoding="utf-8")
    r = call(ctx, unit, ["screen", "--references", str(folder / "refs.json"), "--score", str(score_file)])
    return None if r is None else {"flag": r.get("outcome") == "hit", "score": float(r.get("max_overlap") or 0.0)}


def positive_result(found, targets):
    """Detected when every target is overlapped on its track by a non-source match; score = min over targets of the
    largest overlapping match score (0 when a target is missed)."""
    best = []
    for t in targets:
        over = [m["score"] for m in found if not m.get("source") and m.get("track") == t["track"]
                and m.get("start_tick", 0) < t["end_tick"] and t["start_tick"] < m.get("end_tick", 0)]
        best.append(max(over) if over else 0.0)
    return {"flag": all(b > 0 for b in best), "score": min(best) if best else 0.0}


# ------------------------------------------------------------------------------------------------- statistics
def primary_test(per_song):
    vals = list(per_song.values())
    t = stats.cluster_mean_t([[v] for v in vals], MU)
    if len(vals) >= 2 and len(set(vals)) == 1:  # no between-song variation: the limit of the t test
        return (0.0 if vals[0] > MU else 1.0), f"all {len(vals)} per-song recalls equal {vals[0]}: limit p used"
    return t.get("p_greater"), t.get("reason")


def recall_row(cases, det):
    by_song = {}
    for c in cases:
        if c[det] is not None:
            by_song.setdefault(c["song"], []).append(1.0 if c[det]["flag"] else 0.0)
    per_song = {s: sum(v) / len(v) for s, v in sorted(by_song.items())}
    row = stats.cluster_bootstrap_ci(list(by_song.values()), resamples=RESAMPLES, effect=f"{det} recall")
    est = sum(per_song.values()) / len(per_song) if per_song else float("nan")
    return dict(row, estimate=est, per_song=per_song, n_songs=len(per_song))


def refused_listing(cases):
    """Chore C36 (deviation-log E04 row of 2026-12-05): the refused plantings by song, each with its transform, size
    and refusal code. They are excluded from the primary's per-song recall."""
    out = {}
    for c in cases:
        if "refusal" in c:
            out.setdefault(c["song"], []).append({"case": c["id"], "transform": c["transform"], "size": c["level"],
                                                  "refusal_code": c["refusal"]["code"], "exit": c["refusal"]["exit"]})
    return out


def refusals_as_misses(cases, primary_estimate):
    """Chore C36: the registered sensitivity. Per-song recall of the motif finder over every planting (672 in the run
    of record) with a refused planting counted as a miss; other unobserved cases stay excluded as in the primary.
    Estimate and interval only; a disagreement with the primary (the two on different sides of 0.8) is named."""
    rows = [dict(c, motif={"flag": False}) if "refusal" in c else c for c in cases]
    row = recall_row(rows, "motif")
    n = sum(1 for c in rows if c["motif"] is not None)
    out = {"metric": "mean per-song recall of the motif finder, refused plantings counted as misses",
           "denominator": n, "planned": len(cases), "refused": sum("refusal" in c for c in cases),
           "estimate": row["estimate"], "interval": row["interval"], "interval_method": "cluster_bootstrap_ci",
           "per_song": row["per_song"], "n_songs": row["n_songs"], "disagreement": None}
    if primary_estimate is not None and row["n_songs"] and (row["estimate"] > MU) != (primary_estimate > MU):
        out["disagreement"] = (f"primary estimate {primary_estimate:.6g} and sensitivity estimate {row['estimate']:.6g} "
                               f"fall on different sides of {MU}")
    return out


def rate(k, n):
    lo, hi = stats.wilson(k, n) if n else (None, None)
    return {"k": k, "n": n, "rate": k / n if n else None, "wilson": [lo, hi] if n else None}


def auc_row(cases, negs, det):
    clusters = {}
    for c in cases:
        if c[det] is not None:
            clusters.setdefault(c["song"], []).append((1, c[det]["score"]))
    for g in negs:
        if g[det] is not None:
            clusters.setdefault(g["motif_song"], []).append((0, g[det]["score"]))

    def auc(units):
        """Mann-Whitney AUC from mid-ranks (equal to stats.auc_mann_whitney, fast enough for the bootstrap)."""
        n1 = sum(k for k, _ in units)
        n0 = len(units) - n1
        if not n1 or not n0:
            return float("nan")
        order = sorted(units, key=lambda u: u[1])
        rank_sum, i = 0.0, 0
        while i < len(order):
            j = i
            while j < len(order) and order[j][1] == order[i][1]:
                j += 1
            rank_sum += sum(k for k, _ in order[i:j]) * (i + j + 1) / 2
            i = j
        return (rank_sum - n1 * (n1 + 1) / 2) / (n1 * n0)

    units = [u for v in clusters.values() for u in v]
    row = stats.cluster_bootstrap_ci(list(clusters.values()), stat=auc, resamples=RESAMPLES, effect=f"{det} roc auc")
    return dict(row, estimate=auc(units))


def calibrate(cases, negs, det, fold):
    def pts(songs):
        return ([c[det]["score"] for c in cases if c["song"] in songs and c[det] is not None],
                [g[det]["score"] for g in negs if g["motif_song"] in songs and g[det] is not None])

    pos, neg = pts(fold["calibration"])
    if not pos or not neg:
        return {"status": "not_estimable", "reason": "calibration fold lacks positives or negatives"}
    best = None
    for thr in sorted(set(pos + neg)):
        j = sum(s >= thr for s in pos) / len(pos) - sum(s >= thr for s in neg) / len(neg)
        if best is None or j >= best[0]:
            best = (j, thr)
    tp, tn = pts(fold["test"])
    return {"threshold": best[1], "calibration_youden": best[0],
            "test_recall": rate(sum(s >= best[1] for s in tp), len(tp)),
            "test_false_positive": rate(sum(s >= best[1] for s in tn), len(tn))}


# ------------------------------------------------------------------------------------------------- analysis
def analyze(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in (catalog or {}).get("result", {}).get("commands", [])}
    missing = [c for c in ("lab plant", "lab detect", "screen") if c not in ids]
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"no studio {', '.join(missing)} in this build",
                "coverage": [{"unit": "672 cases", "status": "no_" + missing[0].replace(" ", "_")}]}
    seeds = {(e["song"], e["transform"]): e["seed"]
             for e in json.loads((ctx.root / SEEDS).read_text(encoding="utf-8"))["entries"]}
    mg286 = mg286_plans(ctx.root)
    work = ctx.out_dir / "cases"
    cases, negs, refusals = [], [], {}  # refusals: case id -> {exit, code} (chore C36; kept out of cases.json)
    for song in BRIEFS:
        src = ctx.root / SONGS / f"{song}.mgl"
        for t in USE_TRANSFORMS:
            ti = TRANSFORMS.index(t)
            for level in LEVELS:
                cid = f"{song}-{t}-L{level}"
                d = work / cid
                d.mkdir(parents=True, exist_ok=True)
                case = {"id": cid, "song": song, "transform": t, "level": level, "seed": seeds[(song, t)],
                        "targets": None, **{k: None for k in DETECTORS}}
                cases.append(case)
                refused = []
                r = call(ctx, cid + "|plant", ["lab", "plant", "--song", str(src), "--transform", t, "--level",
                                               str(level), "--seed", str(case["seed"]), "--out", str(d / "p.mgproj"),
                                               "--labels-out", str(d / "labels.json"), "--overwrite"], refused)
                if r is None:
                    if refused:
                        refusals[cid] = {"exit": refused[0][0], "code": refused[0][1]}
                    continue
                occ = json.loads((d / "labels.json").read_text(encoding="utf-8")).get("occurrences") or []
                if not occ:
                    ctx.exclude(cid + "|plant", "no planted occurrence in the labels")
                    continue
                case["targets"] = [{k: o[k] for k in ("track", "start_tick", "end_tick")} for o in occ]
                for det in ("motif", "development"):
                    found = detect(ctx, f"{cid}|{det}", d / "p.mgproj", det, d / "labels.json")
                    case[det] = None if found is None else positive_result(found, case["targets"])
                case["screen"] = screen(ctx, cid + "|screen", d / "screen", song, src, d / "p.mgproj")
            labels = work / f"{song}-{t}-L1" / "labels.json"
            if not labels.is_file():
                continue
            for source, against, file in negative_targets(ctx.root, song, ti, mg286):
                nid = f"{source}-{song}-{t}"
                g = {"id": nid, "source": source, "motif_song": song, "transform": t, "against": against,
                     "related": related(song, against), **{k: None for k in DETECTORS}}
                negs.append(g)
                for det in ("motif", "development"):
                    found = detect(ctx, f"{nid}|{det}", file, det, labels)
                    if found is not None:
                        g[det] = {"flag": bool(found), "score": max([m["score"] for m in found] or [0.0])}
                g["screen"] = screen(ctx, nid + "|screen", work / "neg" / nid, song, src, file)
    (ctx.out_dir / "cases.json").write_text(json.dumps({"related_by_construction": RELATED_BY_CONSTRUCTION,
                                                         "related_source": RELATED_SOURCE, "cases": cases,
                                                         "negatives": negs}, indent=1, sort_keys=True),
                                            encoding="utf-8")
    fold = folds()
    unrelated = [g for g in negs if not g["related"]]
    secondary = {"folds": fold, "related_by_construction": {"pairs": RELATED_BY_CONSTRUCTION, "source": RELATED_SOURCE},
                 "recall": {}, "recall_by_transform": {}, "false_positive": {}, "auc": {}, "calibrated": {},
                 "related_flags": [{"id": g["id"], "detectors": [d for d in DETECTORS if g[d] and g[d]["flag"]]}
                                   for g in negs if g["related"] and any(g[d] and g[d]["flag"] for d in DETECTORS)]}
    for det in DETECTORS:
        secondary["recall"][det] = recall_row(cases, det)
        secondary["recall_by_transform"][det] = {
            t: rate(sum(c[det]["flag"] for c in cases if c["transform"] == t and c[det]),
                    sum(1 for c in cases if c["transform"] == t and c[det])) for t in USE_TRANSFORMS}
        fp = {}
        for source in ("a", "b", "c"):
            rows = [g for g in negs if g["source"] == source and g[det] is not None]
            if source == "c" and isinstance(mg286, str):
                fp[source] = {"status": "not_estimable", "reason": mg286}
                continue
            prim = [g for g in rows if not g["related"]]
            fp[source] = {"primary_view": rate(sum(g[det]["flag"] for g in prim), len(prim)),
                          "sensitivity_view": rate(sum(g[det]["flag"] for g in rows), len(rows))}
        secondary["false_positive"][det] = fp
        secondary["auc"][det] = {"primary_view": auc_row(cases, unrelated, det),
                                 "sensitivity_view": auc_row(cases, negs, det)}
        secondary["calibrated"][det] = calibrate(cases, unrelated, det, fold)
    rec = secondary["recall"]["motif"]
    per_song = rec["per_song"]
    marked = [dict(c, refusal=refusals[c["id"]]) if c["id"] in refusals else c for c in cases]
    secondary["refused_plantings"] = refused_listing(marked)
    secondary["recall_refusals_as_misses"] = refusals_as_misses(marked, rec["estimate"] if per_song else None)
    if len(per_song) < 2:
        return {"outcome": "not_estimable", "reason": f"{len(per_song)} song(s) with an observed motif-finder recall",
                "coverage": [{"unit": c["id"], "status": "observed" if c["motif"] else "excluded"} for c in cases],
                "secondary": secondary}
    p, note = primary_test(per_song)
    vals = list(per_song.values())
    sd = math.sqrt(sum((v - rec["estimate"]) ** 2 for v in vals) / (len(vals) - 1))
    by_type = secondary["recall_by_transform"]["motif"]
    failing = [t for t, r in by_type.items() if r["n"] and r["rate"] < 0.5]
    support = p is not None and p < 0.05 and rec["estimate"] > MU
    outcome = "support" if support else "contrary" if failing else "null"
    res = {"outcome": outcome,
           "primary": {"metric": "mean per-song recall of the R6-019 motif finder at the shipped threshold",
                       "estimate": rec["estimate"], "interval": rec["interval"], "interval_method": "cluster_bootstrap_ci",
                       "n": len(per_song), "cases": sum(1 for c in cases if c["motif"]), "p_raw": p,
                       "test": "cluster_mean_t one-sided (H1: mean per-song recall > 0.8)", "mu": MU,
                       "support_raw": support, "mde": D_MDE * sd, "mde_rule": "d 0.52 x per-song SD (recall units)",
                       "per_song": per_song, "falsifier_types": failing},
           "secondary": secondary}
    if note:
        res["primary"]["note"] = note
    if outcome == "contrary":
        res["reason"] = f"motif-finder recall below 0.5 for {', '.join(failing)}"
    elif failing:
        res["notes"] = f"support predicate holds; falsifier types also below 0.5: {', '.join(failing)}"
    return res
