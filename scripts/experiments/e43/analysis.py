"""E43 known-groups and graded sensitivity of metrics to their constructs (MG-800, R6-148): registered analysis, run by
run_experiment.py.

Every construct of the planting library (R6-145) is planted at levels 0..5 with three seeds by `studio validity levels`
and every metric is read on every piece. Per song and declared (construct, metric) pair the seed-mean value per level
gives a direction-signed Spearman rho; the song value is the mean signed rho of the declared pairs minus 0.8. Two
strata, never pooled: H, the holdout songs (primary: one one-sided exact Wilcoxon signed-rank p over the song values,
Hodges-Lehmann shift), read only from a holdout folder that `corpus.py holdout verify` reports `verified` (or a folder
given by the caller: tests pass a synthetic stand-in); M, the 24 main-set songs (secondaries), used only when the
regenerated levels equal the MG-717 frozen level-set manifest. Two control metrics (constant, seeded random) must
fail; one that holds voids the test. Raw p only (Holm once in R6-090, family C13-R1).
"""
import hashlib
import json
import math
import random
from pathlib import Path

import corpus
import stats

SEEDS = (20261203, 20261204, 20261205)
LEVELS = (0, 1, 2, 3, 4, 5)
CONSTRUCTS = None  # None = every construct the planting library reports
MAX_SONGS = None  # None = every song of a stratum (the dry run bounds it)
THRESHOLD = 0.8
RESAMPLES = stats.BOOTSTRAP_RESAMPLES
MAIN_SONGS = "tests/fixtures/r6/main/songs"
LEVELS_MANIFEST = "tests/r6/metamorphic/levels/manifest.json"
LEVELS_FROZEN = "tests/r6/metamorphic/levels/frozen.json"
CONTROLS = ("control.constant", "control.random")
# Construct-to-metric map with expected directions (+1: the value rises with the planted level), written from the
# metric definitions before any run (preregistration mismatch 1: no R6-006 file holds this map).
CONSTRUCT_MAP = {
    "repetition": [("form.self_similarity_mean", 1), ("form.repeated_block_coverage", 1),
                   ("development.novelty_ratio", -1), ("interval.longest_repeat", 1)],
    "loop_form": [("form.section_contrast", -1), ("song.section_contrast", -1), ("form.self_similarity_mean", 1)],
    "motif_recurrence": [("melody.motif_recurrence", 1), ("form.motif_recurrence", 1), ("song.hook_recurrence", 1)],
    "pitch_order": [("melody.stepwise_ratio", -1), ("interval.mean_abs", 1), ("interval.leap_ratio", 1),
                    ("harmony.voice_leading_smoothness", -1)],
    "onset_regularity": [("rhythm.meter_coherence", -1), ("rhythm.metric_accent_alignment", -1),
                         ("rhythm.groove_consistency", -1), ("expression.microtiming", 1)],
    "chord_fit": [("harmony.chord_tone_ratio", -1), ("harmony.chord_tone_duration", -1),
                  ("song.melody_chord_tone_time", -1)],
    "register_separation": [("arrangement.register_collisions", 1), ("arrangement.role_separation", -1),
                            ("voice.crossing_rate", 1)],
    "dynamics": [("expression.velocity_range", -1), ("expressive.dynamic_range", -1)],
    "density": [("rhythm.onset_entropy", 1), ("pitch.repeated_ratio", 1), ("rhythm.ioi_median", -1)],
}
REDTEAM = {"RT-C15-2": "no studio command applies the shipped self-calibrated recurrence bands to planted levels",
           "RT-C16-1": "no studio command scores cross-part metrics on shuffled part pairings"}
DEVIATIONS = [
    "E43 method note: the construct-to-metric map is declared in this analysis (CONSTRUCT_MAP) before any run; no "
    "R6-006 file holds it. The runner's scripts hash freezes it.",
    "E43 method note: RT-C15-2 and RT-C16-1 have no studio command on this build and are recorded not_estimable.",
    "E43 method note: per-metric permutation p is the sign-flip test of the per-song signed rhos (shuffled levels make "
    "a song's rho symmetric about 0).",
]


def clean(x):
    if isinstance(x, float) and not math.isfinite(x):
        return None
    if isinstance(x, (list, tuple)):
        return [clean(v) for v in x]
    if isinstance(x, dict):
        return {k: clean(v) for k, v in x.items()}
    return x


def sha_text(text):
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def control_value(name, song, construct, seed, level):
    """The two control metrics: a constant, and a seeded random value independent of the level."""
    if name == "control.constant":
        return 0.0
    return random.Random(f"E43-control-{song}-{construct}-{seed}-{level}").random()


def plant(ctx, song, seed):
    """`studio validity levels` for one song and seed: ("ok", result) or ("excluded" | "refused", None)."""
    args = ["validity", "levels", "--input", str(song), "--seed", str(seed)]
    if CONSTRUCTS:
        args += ["--construct", ",".join(CONSTRUCTS)]
    code, env = ctx.studio("release", "midigenesis_ws", args)
    if code is None or code == 1 or (code != 0 and env is None):
        return "excluded", None
    if code != 0:
        return "refused", None
    return "ok", (env or {}).get("result") or {}


def stratum_songs(ctx, stratum, songs):
    """Per song: {status, table {construct: {metric: [seed-mean per level]}}, raw {construct: {metric: {level: [per
    seed]}}}, hashes {construct: {seed: [output sha per level]}}, eligible, planted}."""
    out, excluded = {}, []
    for song in songs[:MAX_SONGS] if MAX_SONGS else songs:
        name, rec = song.stem, {"status": "ok", "raw": {}, "hashes": {}, "eligible": {}, "planted": {}, "dropped": []}
        for seed in SEEDS:
            st, res = plant(ctx, song, seed)
            if st != "ok":
                ctx.exclude(f"{stratum}:{name}:{seed}", "crash or timeout" if st == "excluded" else "refused")
                excluded.append({"id": f"{stratum}:{name}", "seed": seed, "reason": st})
                rec["status"] = st
                break
            levels = res.get("levels") or list(LEVELS)
            for piece in res.get("pieces") or []:
                c, lvl, lab = piece["construct"], int(piece["level"]), piece.get("label") or {}
                if piece.get("status") != "ok" and c not in rec["dropped"]:
                    rec["dropped"].append(c)
                rec["hashes"].setdefault(c, {}).setdefault(seed, {})[lvl] = lab.get("output_sha256") or piece.get("piece_sha256")
                rec["eligible"][c] = lab.get("eligible")
                rec["planted"].setdefault(c, {}).setdefault(lvl, {})[seed] = lab.get("planted")
            for c, metrics in (res.get("song") or {}).items():
                for m, series in metrics.items():
                    for lvl, v in zip(levels, series or []):
                        if isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v):
                            rec["raw"].setdefault(c, {}).setdefault(m, {}).setdefault(int(lvl), []).append(float(v))
                for cm in CONTROLS:
                    for lvl in levels:
                        rec["raw"].setdefault(c, {}).setdefault(cm, {}).setdefault(int(lvl), []).append(
                            control_value(cm, name, c, seed, lvl))
        out[name] = rec
    return out, excluded


def signed_rho(rec, construct, metric, direction):
    """direction x Spearman rho of (level, seed-mean value); 0 when undefined (constant), None when unknown."""
    series = ((rec["raw"].get(construct) or {}).get(metric)) or {}
    lv = [lvl for lvl in sorted(series) if series[lvl]]
    if construct in rec["dropped"] or len(lv) < 2:
        return None
    rho = stats.spearman(lv, [stats.mean(series[lvl]) for lvl in lv])
    return 0.0 if math.isnan(rho) else direction * rho


def song_rows(stratum, recs):
    rows = []
    for name, rec in sorted(recs.items()):
        pairs = {}
        if rec["status"] == "ok":
            for c, ms in CONSTRUCT_MAP.items():
                for m, d in ms:
                    r = signed_rho(rec, c, m, d)
                    if r is not None:
                        pairs[f"{c}/{m}"] = r
        value = stats.mean(list(pairs.values())) - THRESHOLD if pairs else None
        rows.append({"stratum": stratum, "song": name, "status": rec["status"] if pairs or rec["status"] != "ok"
                     else "inapplicable", "pairs": pairs, "value": value})
    return rows


def verdict(per_song):
    """holds: median signed rho >= 0.8 and song-bootstrap lower bound > 0; undetermined: interval spans 0.8."""
    if len(per_song) < 2:
        return "not_estimable", stats.median(per_song) if per_song else None, [None, None]
    row = stats.percentile_bootstrap_ci(per_song, stats.median, RESAMPLES, stats.BOOTSTRAP_SEED, effect="median_rho")
    med, (lo, hi) = stats.median(per_song), row["interval"]
    if med >= THRESHOLD and lo > 0:
        return "holds", med, [lo, hi]
    if lo <= THRESHOLD <= hi:
        return "undetermined", med, [lo, hi]
    return "fails", med, [lo, hi]


def cluster_rows(ok, c, m, d, min_clusters):
    """Monotonicity and known-groups rows of one metric. Song-cluster intervals only with at least the validated
    number of clusters (MG-721 gate); below it the point values and the reason, never a smaller-cluster interval."""
    series = {n: (r["raw"].get(c) or {}).get(m) or {} for n, r in ok.items() if c not in r["dropped"]}
    series = {n: s_ for n, s_ in series.items() if s_}
    rows = [(n, lvl, stats.mean(vals)) for n, s_ in series.items() for lvl, vals in s_.items() if vals]
    groups = [(n, s_.get(LEVELS[-1], []), s_.get(LEVELS[0], [])) for n, s_ in series.items()]
    groups = [(n, h, lo) if d > 0 else (n, lo, h) for n, h, lo in groups]
    if len(series) >= min_clusters:
        mono, kg = stats.monotonicity(rows, d, RESAMPLES), stats.known_groups(groups, RESAMPLES)
        return mono, kg
    reason = f"{len(series)} songs, below the validated {min_clusters} clusters: point value only"
    lv = [x[1] for x in rows]
    rho = stats.spearman(lv, [x[2] for x in rows]) if rows else float("nan")
    viol = sum(1 for s_ in series.values() for a, b in zip(sorted(s_), sorted(s_)[1:])
               if d * (stats.mean(s_[b]) - stats.mean(s_[a])) < 0)
    hi = [v for _, h, _ in groups for v in h]
    lo = [v for _, _, low in groups for v in low]
    point = lambda v: {"estimate": v, "interval": [None, None], "reason": reason}  # noqa: E731
    mono = {"rho": point(rho), "violations": viol, "dead_zones": None}
    kg = {"auc": point(stats.auc_mann_whitney(hi, lo)), "cliffs_delta": point(stats.cliffs_delta(hi, lo))}
    return mono, kg


def metric_rows(stratum, recs, min_clusters):
    ok = {n: r for n, r in sorted(recs.items()) if r["status"] == "ok"}
    pairs = [(c, m, d, False) for c, ms in CONSTRUCT_MAP.items() for m, d in ms]
    constructs = sorted({c for r in ok.values() for c in r["raw"]})
    pairs += [(c, cm, 1, True) for c in constructs for cm in CONTROLS]
    rows = []
    for c, m, d, control in pairs:
        per_song = [x for x in (signed_rho(r, c, m, d) for r in ok.values()) if x is not None]
        v, med, iv = verdict(per_song)
        mono, kg = cluster_rows(ok, c, m, d, min_clusters)
        leak = {}
        for other in constructs:
            if other != c:
                xs = [x for x in (signed_rho(r, other, m, d) for r in ok.values()) if x is not None]
                if xs:
                    leak[other] = stats.mean(xs)
        perm = stats.permutation_test(per_song) if per_song else {"p_two_sided": None}
        rows.append({"stratum": stratum, "construct": c, "metric": m, "direction": d, "control": control,
                     "verdict": v, "median_song_rho": med, "median_interval": iv, "n_songs": len(per_song),
                     "rho": {"estimate": mono["rho"]["estimate"], "interval": mono["rho"]["interval"]},
                     "violations": mono["violations"], "dead_zones": mono["dead_zones"],
                     "auc": {"estimate": kg["auc"]["estimate"], "interval": kg["auc"]["interval"]},
                     "cliffs_delta": {"estimate": kg["cliffs_delta"]["estimate"], "interval": kg["cliffs_delta"]["interval"]},
                     "known_groups": "loop vs form (level 5 vs 0)" if c == "loop_form" else "level 5 vs level 0",
                     "permutation_p": perm["p_two_sided"], "leakage": leak,
                     "leakage_max_abs": max((abs(x) for x in leak.values()), default=None)})
    adj = stats.bh([(i, r["permutation_p"]) for i, r in enumerate(rows) if not r["control"]])
    for a in adj:
        rows[a["id"]]["bh_p"], rows[a["id"]]["bh_rejected"] = a["adjusted_p"], a["rejected"]
    return rows


def level_manifest(recs):
    """The level set of a stratum in the MG-717 manifest structure (outputs_sha256 over levels, then seeds)."""
    entries = []
    for name, rec in sorted(recs.items()):
        if rec["status"] != "ok":
            continue
        for c in sorted(rec["hashes"]):
            hs = rec["hashes"][c]
            outs = "".join(f"{hs.get(s, {}).get(lvl)}\n" for lvl in LEVELS for s in SEEDS)
            entries.append({"song_id": name, "construct": c, "eligible": rec["eligible"].get(c),
                            "planted": [[rec["planted"].get(c, {}).get(lvl, {}).get(s) for s in SEEDS] for lvl in LEVELS],
                            "outputs_sha256": sha_text(outs)})
    return {"schema": "midigenesis.r6.construct_levels.v1", "seeds": [str(s) for s in SEEDS], "levels": len(LEVELS),
            "entries": entries}


def freeze_check(root, regenerated):
    """(matches, detail): the MG-717 manifest is the frozen one and every regenerated entry equals its entry."""
    try:
        raw = (root / LEVELS_MANIFEST).read_bytes()
        frozen = json.loads((root / LEVELS_FROZEN).read_text(encoding="utf-8"))["manifest_sha256"]
    except (OSError, ValueError, KeyError):
        return False, {"reason": "frozen level-set manifest unreadable"}
    if hashlib.sha256(raw).hexdigest() != frozen:
        return False, {"reason": "manifest.json differs from frozen.json manifest_sha256"}
    want = {(e["song_id"], e["construct"]): e["outputs_sha256"] for e in json.loads(raw.decode("utf-8"))["entries"]}
    differing = [f"{e['song_id']}/{e['construct']}" for e in regenerated["entries"]
                 if want.get((e["song_id"], e["construct"])) != e["outputs_sha256"]]
    return not differing and bool(regenerated["entries"]), {"frozen_sha256": frozen, "compared": len(regenerated["entries"]),
                                                             "differing": len(differing), "differing_entries": differing[:20]}


def one_sided(ctx, d):
    if ctx.fallback_active:
        t = stats.sign_test(d)
        return t["p_greater"], t["p_less"], "sign_test"
    t = stats.wilcoxon_signed_rank(d)
    return t["p_greater"], t["p_less"], "wilcoxon_signed_rank_exact"


_MDE = {}


def mde_at(n):
    if n not in _MDE:
        _MDE[n] = stats.mde(lambda e: stats.power_wilcoxon(n, e)["power"], hi=5.0)
    v = _MDE[n]
    return (v, None) if v is not None else (5.0, f"power 0.8 not reached for d <= 5 at n = {n}; the value is the bound")


def holdout_songs(ctx, holdout):
    """(songs, problem): the given folder, or the verified repository holdout; problem names why it cannot be used."""
    if holdout is not None:
        return sorted(Path(holdout).glob("*.mgl")), None
    try:
        doc = corpus.holdout_verify(ctx.root)
    except corpus.HoldoutExit as e:
        return [], f"holdout not verified: {e}"
    if doc.get("outcome") != "verified":
        return [], f"holdout not verified: {doc.get('outcome')}"
    record = json.loads((ctx.root / corpus.UNSEAL_RECORD).read_text(encoding="utf-8"))
    skip = {x.get("file") for x in record.get("excluded") or []}
    folder = ctx.root / corpus.HOLDOUT_DIR
    return [p for p in sorted((folder / "songs").glob("*.mgl")) if f"songs/{p.name}" not in skip], None


def cluster_minimum(root):
    """The validated minimum number of clusters of cluster_bootstrap_ci (validated_methods.json; 12 if unreadable)."""
    try:
        row = json.loads((root / "scripts/experiments/validated_methods.json").read_text(encoding="utf-8"))["methods"]
        return int(row["cluster_bootstrap_ci"].get("min_clusters") or 12)
    except (OSError, ValueError, KeyError, TypeError):
        return 12


def write(ctx, name, obj):
    (ctx.out_dir / name).write_text(json.dumps(clean(obj), indent=1, sort_keys=True), encoding="utf-8")


def of_record(ctx):
    """C13: the holdout raw table is written only by the run of record (research condition 5)."""
    return getattr(ctx, "mode", None) == "registered"


def raw_table(ctx, h_rows):
    """C13: E39's raw table of the primary: per holdout song, the song value (mean signed rho minus 0.8; seeds are
    averaged per level before rho, so no seed and aggregation skipped); a crashed or refused song is a technical
    failure, an inapplicable one (no declared pair defined) null."""
    rows = [stats.raw_row(r["song"], "threshold_0.8", r["value"], None, r["status"] in ("ok", "inapplicable"))
            for r in h_rows]
    stats.write_raw_table(ctx.out_dir, rows, "threshold_0.8", skipped=["aggregation"])


def analyze(ctx, holdout=None):
    h_songs, problem = holdout_songs(ctx, holdout)
    if problem:
        ctx.check("holdout", "missing", problem)
        return {"outcome": "not_estimable", "reason": problem, "coverage": [{"stratum": "H", "status": problem}]}
    ctx.check("holdout", "ok", f"{len(h_songs)} holdout songs")
    h, h_excl = stratum_songs(ctx, "H", h_songs)
    m, m_excl = stratum_songs(ctx, "M", sorted((ctx.root / MAIN_SONGS).glob("*.mgl")))
    h_rows, m_rows = song_rows("H", h), song_rows("M", m)
    h_manifest = level_manifest(h)
    write(ctx, "levels-manifest-h.json", h_manifest)
    h_manifest_sha = hashlib.sha256((json.dumps(h_manifest, indent=1, sort_keys=True)).encode("utf-8")).hexdigest()
    matches, level_set = freeze_check(ctx.root, level_manifest(m))
    min_clusters = cluster_minimum(ctx.root)
    metrics = metric_rows("H", h, min_clusters)
    m_status = "ok" if matches else "not_estimable: level_set_mismatch"
    if matches:
        metrics += metric_rows("M", m, min_clusters)
    write(ctx, "songs.json", h_rows + m_rows)
    if of_record(ctx):
        raw_table(ctx, h_rows)
    write(ctx, "metrics.json", metrics)

    def summary(stratum):
        rs = [r for r in metrics if r["stratum"] == stratum and not r["control"]]
        return {v: sum(r["verdict"] == v for r in rs) for v in ("holds", "fails", "undetermined", "not_estimable")}

    by = {(r["construct"], r["metric"]): r["verdict"] for r in metrics if r["stratum"] == "M" and not r["control"]}
    same = [r for r in metrics if r["stratum"] == "H" and not r["control"] and (r["construct"], r["metric"]) in by]
    agree = sum(by[(r["construct"], r["metric"])] == r["verdict"] for r in same)
    controls = [{k: r[k] for k in ("stratum", "construct", "metric", "verdict", "median_song_rho")}
                for r in metrics if r["control"]]
    secondary = {"strata": {"H": {"status": "ok", "songs": len(h_rows), "verdicts": summary("H")},
                            "M": {"status": m_status, "songs": len(m_rows), "verdicts": summary("M") if matches else None}},
                 "level_set": dict(level_set, regenerated_matches=matches), "h_manifest_sha256": h_manifest_sha,
                 "agreement": {"pairs": len(same), "same_verdict": agree,
                               "share": agree / len(same) if same else None},
                 "controls": controls, "construct_map": {c: [[m_, d] for m_, d in ms] for c, ms in CONSTRUCT_MAP.items()},
                 "redteam": {k: f"not_estimable: {v}" for k, v in REDTEAM.items()}, "excluded": h_excl + m_excl,
                 "deviations": DEVIATIONS}
    coverage = [{"id": f"{r['stratum']}:{r['song']}", "status": r["status"]} for r in h_rows + m_rows]
    held = [c for c in controls if c["verdict"] == "holds"]
    d = [r["value"] for r in h_rows if r["value"] is not None]
    if held:
        return clean({"outcome": "not_estimable", "coverage": coverage, "secondary": secondary,
                      "reason": "void: control metric(s) met the monotonicity rule: "
                                + ", ".join(f"{c['stratum']} {c['construct']}/{c['metric']}" for c in held)})
    if len(d) < 2:
        return clean({"outcome": "not_estimable", "coverage": coverage, "secondary": secondary,
                      "reason": f"{len(d)} holdout song value(s) left after exclusions; 2 needed"})
    p, p_less, method = one_sided(ctx, d)
    hl = stats.hodges_lehmann(d, resamples=RESAMPLES)
    mde, note = mde_at(len(d))
    primary = {"metric": "per holdout song: mean direction-signed Spearman rho of the construct-declared metrics "
                         "minus 0.8; one-sided test that the song values exceed 0, Hodges-Lehmann shift",
               "stratum": "H", "estimate": hl["estimate"], "interval": hl["interval"], "interval_method": hl["method"],
               "p_raw": p, "method": method, "n_units": len(d), "zeros": hl["zeros"], "song_values": d,
               "mde": mde, "mde_note": note, "mde_unit": "standardised paired effect d", "threshold": THRESHOLD}
    if p < 0.05 and hl["estimate"] > 0:
        outcome, reason = "support", None
    elif p_less < 0.05 and hl["estimate"] < 0:
        outcome, reason = "contrary", f"song values below the threshold: one-sided p (below) = {p_less:.4g}"
    else:
        outcome, reason = "null", None
    res = {"outcome": outcome, "primary": primary, "secondary": secondary, "coverage": coverage}
    if reason:
        res["reason"] = reason
    return clean(res)
