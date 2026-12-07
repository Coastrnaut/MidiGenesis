"""E59 trivial-generator controls for the headline metrics (MG-815, R6-223): registered analysis, run by run_experiment.py.

A contrast on one representation. The 24 R6-004 songs are realised to SMF (`studio snapshot --seed 20261203`); three
trivial generators written here (a constant repeated chord, a diatonic arpeggio loop, uniform random notes) write SMF
controls at each song's length, tempo and metre for three seeds (216 controls, sha256 list in controls.json before any
score); the accepted recorded plans of each provider (R6-220 loader, corpus.py) are realised with their cell seed. Every
file is scored with `studio analyze --all --input FILE.mid`, which reads it with the legacy MIDI import into a fresh
workspace, so no arm keeps declared structure the others lack.

Primary: per generator the composite AUC of the songs over the controls (Mann-Whitney), a one-sided bootstrap test of
H0: AUC <= 0.75 (10,000 resamples, seed 20261203, each sample resampled on its own) and a 95% percentile interval; the
primary raw p is the largest of the three (intersection-union). Secondaries: per-metric AUC per generator and reference
set (raw p with an id for headline metrics with a claimed direction; recorded plans resampled by prompt cluster), the
metrics whose control median beats the reference median, and the registry-wide share of separating metrics.

Outcome (spec FR-005): not_estimable when the studio analysis reports no composite or a song or control is not
observed; contrary when a generator's composite AUC interval lies wholly below 0.5; support when the raw p < 0.05 and
every AUC > 0.75 (R6-090 judges the Holm-adjusted p); null otherwise. Directions come from `studio metrics card --all`:
conformance and guard metrics claim higher; descriptors claim none.
"""
import json
import math
from pathlib import Path

import corpus
import smf
import stats

# C13 (amendment (h), docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1
# table; the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered.
RAW_TABLE_NOT_REPRESENTABLE = (
    "two-sample composite AUC of the songs over each generator's controls against 0.75 (bootstrap, each "
    "sample resampled on its own), intersection-union over three generators; no paired units"
)

SONGS = [f"main-{n:02d}" for n in range(1, 25)]
SONG_DIR = "tests/fixtures/r6/main/songs"
SEEDS = (20261203, 20261204, 20261205)
GENERATORS = ("chord", "arpeggio", "random")
RESAMPLES = 10000
BOOT_SEED = 20261203
NULL_AUC = 0.75
MDE_AUC = 0.90  # E59 power statement (RP-175), family level
PPQ = 480
SCALE = (0, 2, 4, 5, 7, 9, 11)  # C major
DIRECTED = ("conformance", "guard")

# The headline list, fixed by the research ruling of 2026-12-06 (docs/lab/paper/v2/deviation-log.md, E59 (2)) from the
# manuscript text only: the composite (primary) plus every registry metric the manuscript names. A metric unknown after
# the SMF import stays in the list as not_estimable with its count.
HEADLINE = ["harmony.chord_tone_ratio", "melody.stepwise_ratio", "melody.leap_recovery", "melody.motif_recurrence",
            "melody.interval_entropy", "melody.phrase_development", "rhythm.accent_alignment", "interval.gap_fill",
            "longform.energy_arc_fit", "tension.curve_correlation"]
PLANNED_PROMPTS = 30  # prompt clusters per provider planned in the entry; the result names the counts actually present

DEVIATIONS = [
    "E59 D1: the entry names scripts/r6/controls/trivial.py; the generators live in scripts/experiments/e59/analysis.py "
    "(lead decision, reversible; owner few-files rule).",
    "E59 D2: the composite is read from the studio analysis result; a build whose `studio analyze` reports none (the "
    "MG-086 composite is printed only by the legacy `midigenesis analyze`, which the runner does not call) ends "
    "not_estimable.",
    "E59 D3: the entry lists no headline metric besides the composite; the research ruling of 2026-12-06 fixes the list "
    "(the composite and 10 manuscript metrics, HEADLINE); a headline metric unknown after the SMF import is reported "
    "not_estimable with its count and stays in the list.",
    "E59 D4: the permutation test of AUC = 0.5 is a two-sample label permutation; the validated permutation_test is a "
    "paired sign-flip test, so that secondary is reported as not computed (the bootstrap AUC intervals carry the same "
    "information; research ruling 2026-12-06).",
    "E59 D7: the composite is never computed by the analysis: without a studio composite on the evidence build the "
    "primary is not_estimable and the secondaries are still reported (research ruling 2026-12-06).",
    "E59 D8: the prompt-cluster counts are the prompts actually present per provider in the R6-220 corpus; the result "
    "names each provider whose count differs from the planned 30.",
    "E59 D5: secondaries carry raw p with ids; Holm within the entry runs in R6-090 (the runner records raw p only).",
    "E59 D6: the entry cites scripts/r6/corpus/loader.py; the R6-220 loader lives at scripts/experiments/corpus.py.",
]


# --------------------------------------------------------------------------------------------------- SMF and controls
def _vlq(n):
    out = [n & 0x7F]
    while n > 0x7F:
        n >>= 7
        out.append(0x80 | (n & 0x7F))
    return bytes(reversed(out))


def write_smf(path, tempo_usec, metre, notes):
    """One-track SMF (format 0, PPQ ticks per quarter, C major) from (onset, pitch, duration, velocity) notes."""
    num, den = metre
    head = [(0, b"\xff\x51\x03" + int(tempo_usec).to_bytes(3, "big")),
            (0, bytes([0xFF, 0x58, 4, num, int(math.log2(den)), 24, 8])), (0, b"\xff\x59\x02\x00\x00")]
    ev = [(t + d, 0, bytes([0x80, p, 0])) for t, p, d, v in notes] + [(t, 1, bytes([0x90, p, v])) for t, p, d, v in notes]
    body, now = b"", 0
    for t, data in head + [(t, data) for t, _, data in sorted(ev)]:
        body += _vlq(t - now) + data
        now = t
    body += b"\x00\xff\x2f\x00"
    Path(path).write_bytes(b"MThd" + (6).to_bytes(4, "big") + (0).to_bytes(2, "big") + (1).to_bytes(2, "big") +
                           PPQ.to_bytes(2, "big") + b"MTrk" + len(body).to_bytes(4, "big") + body)


def shape(path):
    """Length (quarters, whole bars), first tempo and metre of a realised song."""
    song = smf.read(Path(path).read_bytes())
    ends = [on + dur for _, on, _, dur, _, _ in smf.notes(song)]
    tempo = (smf.tempo_map(song) or [(0, 500000)])[0][1]
    metre = (smf.metre_map(song) or [(0, 4, 4)])[0][1:]
    bar_q = metre[0] * 4 / metre[1]
    quarters = math.ceil((max(ends) if ends else 1) / song["ppq"] / bar_q) * bar_q
    return {"tempo_usec": tempo, "metre": list(metre), "quarters": quarters}


def triad(degree, base=60):
    return [base + SCALE[(degree + 2 * k) % 7] + 12 * ((degree + 2 * k) // 7) for k in range(3)]


def make_control(kind, shp, seed):
    """The notes of one trivial control: chord, arpeggio or random (the core's RandomStream, seeded per item)."""
    rng = stats.RandomStream(seed)
    total, beat = int(shp["quarters"] * PPQ), PPQ * 4 // shp["metre"][1]
    bar, eighth = beat * shp["metre"][0], PPQ // 2
    if kind == "chord":
        chord = triad(rng.below(7))
        return [(t, p, beat, 80) for t in range(0, total, beat) for p in chord]
    if kind == "arpeggio":
        start = rng.below(7)
        cycle = [triad((start + o) % 7) for o in (0, 5, 3, 4)]
        return [(t, cycle[(t // bar) % 4][(0, 1, 2, 1)[(t // eighth) % 4]], eighth, 80) for t in range(0, total, eighth)]
    return [(t, 36 + rng.below(61), min((1 + rng.below(4)) * eighth, total - t), 40 + rng.below(71))
            for t in range(0, total, eighth)]


# ------------------------------------------------------------------------------------------------------ studio calls
def failed(ctx, unit, code, env):
    """Status of a studio call; a crash or timeout is a pre-declared technical failure (excluded and listed)."""
    if code is None or (code != 0 and env is None):
        ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return "excluded:timeout" if code is None else f"excluded:exit {code}"
    return None if code == 0 else f"refused:exit {code}"


def realise(ctx, source, seed, out, unit):
    out.parent.mkdir(parents=True, exist_ok=True)
    code, env = ctx.studio("release", "midigenesis_ws", ["snapshot", "--input", str(source), "--seed", str(seed),
                                                         "--out", str(out), "--overwrite"])
    status = failed(ctx, unit, code, env)
    return status or ("observed" if out.is_file() else "no_output")


def composite_of(result):
    c = result.get("composite")
    if isinstance(c, dict) and isinstance(c.get("score"), (int, float)):
        return float(c["score"])
    for m in (result.get("report") or {}).get("metrics", []):
        if m.get("id") == "composite" and isinstance(m.get("value"), (int, float)):
            return float(m["value"])
    return None


def score(ctx, path, unit):
    """(status, {metric: value or None}, composite or None) of one SMF through the legacy import."""
    code, env = ctx.studio("release", "midigenesis_ws", ["analyze", "--all", "--input", str(path)])
    status = failed(ctx, unit, code, env)
    if status:
        return status, {}, None
    result = (env or {}).get("result") or {}
    metrics = (result.get("report") or {}).get("metrics")
    if not isinstance(metrics, list):
        return "no_report", {}, None
    return "observed", {m["id"]: m.get("value") for m in metrics if "id" in m}, composite_of(result)


def directions(ctx):
    code, env = ctx.studio("release", "midigenesis_ws", ["metrics", "card", "--all"])
    cards = (((env or {}).get("result") or {}).get("cards") or []) if code == 0 else []
    return {c["id"]: "higher" if c.get("kind") in DIRECTED else "none" for c in cards if "id" in c}


# --------------------------------------------------------------------------------------------------------- statistics
def rank_auc(a, b):
    """Mann-Whitney AUC P(a > b) + 0.5 P(tie) by mid-ranks (equal to stats.auc_mann_whitney, faster in the bootstrap)."""
    pooled = sorted([(x, 0) for x in a] + [(x, 1) for x in b])
    rank_a, i = 0.0, 0
    while i < len(pooled):
        j = i
        while j < len(pooled) and pooled[j][0] == pooled[i][0]:
            j += 1
        mid = (i + j + 1) / 2.0
        rank_a += mid * sum(1 for k in range(i, j) if pooled[k][1] == 0)
        i = j
    return (rank_a - len(a) * (len(a) + 1) / 2.0) / (len(a) * len(b))


def finite(v):
    return [float(x) for x in v if isinstance(x, (int, float)) and not isinstance(x, bool) and math.isfinite(x)]


def separation(ref, ctrl, clusters=None, boot=True):
    """AUC of ref over ctrl; with boot, the 95% percentile interval and the share of resampled AUCs at or below 0.75
    (each sample resampled on its own; ref by cluster, then item, when clusters are given)."""
    unknown = (len(ref) - len(finite(ref))) + (len(ctrl) - len(finite(ctrl)))
    ref, ctrl = finite(ref), finite(ctrl)
    row = {"n_ref": len(ref), "n_ctrl": len(ctrl), "n_unknown": unknown}
    if not ref or not ctrl:
        return dict(row, auc=None, reason="no known value in a group")
    row["auc"] = round(stats.auc_mann_whitney(ref, ctrl), 6)
    if not boot:
        return row
    cl = [finite(c) for c in clusters if finite(c)] if clusters else None
    if cl is not None:
        stats.CLUSTER_BOOTSTRAPS.append(len(cl))  # MG-721: the runner checks the validated cluster count
    rng, vals = stats.RandomStream(BOOT_SEED), []
    for _ in range(RESAMPLES):
        r = [x for c in stats._draw(rng, cl) for x in stats._draw(rng, c)] if cl else stats._draw(rng, ref)
        vals.append(rank_auc(r, stats._draw(rng, ctrl)))
    return dict(row, interval=[round(stats.quantile7(vals, 0.025), 6), round(stats.quantile7(vals, 0.975), 6)],
                share_at_or_below_null=round(sum(v <= NULL_AUC for v in vals) / len(vals), 6),
                resamples=RESAMPLES, seed=BOOT_SEED, method="percentile_bootstrap_ci (each sample resampled)" +
                (f"; cluster_bootstrap_ci ({len(cl)} prompt clusters)" if cl else ""))


# ---------------------------------------------------------------------------------------------------- reference sets
def recorded_sets(ctx, coverage):
    """{provider: [item]} of the accepted recorded plans, or (None, reason) when the sources are absent."""
    try:
        missing = corpus.missing_local_sources(ctx.root)
    except (OSError, ValueError) as e:
        return None, f"no corpus sources file in this root ({type(e).__name__})"
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return None, f"recorded sources absent from this checkout ({len(missing)}); no cell is synthesised"
    sets = {}
    for r in corpus.load(ctx.root).iter_records("cell"):
        if r["arm"] not in corpus.LLM_ARMS:
            continue
        if r["reason"] == "mgl_sha256_mismatch":
            ctx.exclude(r["id"], "plan file sha256 differs from its cell")
            coverage.append({"set": r["provider"], "unit": r["id"], "status": "excluded:mgl_sha256_mismatch"})
            continue
        if r["grade"] != "bindable":
            continue
        out = ctx.out_dir / "recorded" / f"{len(coverage):05d}.mid"
        status = realise(ctx, ctx.root / r["plan_file"], r["seed"], out, r["id"])
        item = {"set": r["provider"], "unit": r["id"], "cluster": r["prompt"], "model": r.get("model"), "status": status}
        if status == "observed":
            item["status"], item["values"], item["composite"] = score(ctx, out, r["id"])
        coverage.append({k: item[k] for k in ("set", "unit", "status")})
        sets.setdefault(r["provider"], []).append(item)
    return sets, None


def table(ref_items, controls, dirs, headline, set_name, clustered):
    """Per-metric rows of one reference set against each generator, the composite rows and the share summary."""
    ref = [i for i in ref_items if i["status"] == "observed"]
    clusters = None
    if clustered:
        by = {}
        for i in ref:
            by.setdefault(i["cluster"], []).append(i)
    rows, summary, comp = [], {}, {}
    names = sorted({m for i in ref + controls for m in i.get("values", {})} | set(headline))
    for gen in GENERATORS:
        ctrl = [i for i in controls if i["set"] == gen and i["status"] == "observed"]
        known = sep = 0
        for m in names:
            d = dirs.get(m, "none")
            rv, cv = [i["values"].get(m) for i in ref], [i["values"].get(m) for i in ctrl]
            if clustered:
                clusters = [[i["values"].get(m) for i in grp] for grp in by.values()]
            row = dict(metric=m, direction=d, generator=gen, reference_set=set_name, headline=m in headline,
                       **separation(rv, cv, clusters, boot=m in headline and d == "higher"))
            if row["auc"] is None and m in headline:
                row["status"] = "not_estimable"
            if row["auc"] is not None:
                known += 1
                sep += (row["auc"] >= NULL_AUC) if d == "higher" else abs(row["auc"] - 0.5) >= 0.25
                if d == "higher":
                    row["above_median"] = stats.median(finite(cv)) > stats.median(finite(rv))
            rows.append(row)
        summary[gen] = {"metrics_known": known, "separating": sep,
                        "headline_not_estimable": {r["metric"]: r["n_unknown"] for r in rows
                                                   if r["generator"] == gen and r.get("status") == "not_estimable"},
                        "registry_share": round(sep / known, 6) if known else None,
                        "above_median": [r["metric"] for r in rows if r["generator"] == gen and r.get("above_median")]}
        if clustered:
            clusters = [[i["composite"] for i in grp] for grp in by.values()]
        comp[gen] = separation([i["composite"] for i in ref], [i["composite"] for i in ctrl], clusters)
    return rows, summary, comp


# ---------------------------------------------------------------------------------------------------------- analysis
def analyze(ctx):
    coverage, items, controls = [], [], []
    for song in SONGS:  # 1. references realised to SMF
        out = ctx.out_dir / "refs" / f"{song}.mid"
        status = realise(ctx, ctx.root / SONG_DIR / f"{song}.mgl", BOOT_SEED, out, song)
        items.append({"set": "songs", "unit": song, "status": status, "path": out})
    listing = []
    for it in items:  # 2. controls written, hashed and listed before any score
        shp = shape(it["path"]) if it["status"] == "observed" else None
        for gen in GENERATORS:
            for seed in SEEDS:
                unit = f"{gen}-{it['unit']}-s{seed}"
                c = {"set": gen, "unit": unit, "song": it["unit"], "seed": seed, "status": "no_reference_shape"}
                if shp is not None:
                    c["path"] = ctx.out_dir / "controls" / f"{unit}.mid"
                    c["path"].parent.mkdir(parents=True, exist_ok=True)
                    write_smf(c["path"], shp["tempo_usec"], shp["metre"], make_control(gen, shp, seed))
                    c["status"] = "written"
                    listing.append({"unit": unit, "kind": gen, "song": it["unit"], "seed": seed, "shape": shp,
                                    "sha256": corpus.sha256_bytes(c["path"].read_bytes())})
                controls.append(c)
    (ctx.out_dir / "controls.json").write_text(json.dumps({"generator_seed_family": BOOT_SEED, "controls": listing},
                                                          indent=1, sort_keys=True), encoding="utf-8")
    for c in controls:
        if c["status"] == "written" and hasattr(ctx, "keep_song"):
            ctx.keep_song(c["path"], "controls", c["unit"], c["seed"], command="scripts/experiments/e59 " + c["set"])
    dirs = directions(ctx)
    for it in items + controls:  # 3. every arm through the same import
        if it["status"] in ("observed", "written"):
            it["status"], it["values"], it["composite"] = score(ctx, it["path"], it["unit"])
        coverage.append({"set": it["set"], "unit": it["unit"], "status": it["status"]})
    headline = set(HEADLINE)
    rows, summary, comp = table(items, controls, dirs, headline, "songs", False)
    recorded, reason = recorded_sets(ctx, coverage)
    rec_out = {"status": "not_estimable", "reason": reason} if recorded is None else {}
    for prov, its in sorted((recorded or {}).items()):  # never pooled across providers
        r2, s2, c2 = table(its, controls, dirs, headline, prov, True)
        rows += r2
        prompts = len({i["cluster"] for i in its})
        rec_out[prov] = {"plans": len(its), "observed": sum(i["status"] == "observed" for i in its),
                         "prompts": prompts, "planned_prompts": PLANNED_PROMPTS, "summary": s2, "composite": c2}
        if prompts != PLANNED_PROMPTS:
            rec_out[prov]["prompts_note"] = f"{prov}: {prompts} prompt clusters present, not the planned {PLANNED_PROMPTS}"
    (ctx.out_dir / "per-metric.json").write_text(json.dumps({"rows": rows, "summary": {"songs": summary},
                                                             "recorded": rec_out}, indent=1, sort_keys=True),
                                                 encoding="utf-8")
    secondaries = [{"id": f"E59.{r['reference_set']}.{r['generator']}.{r['metric']}", "metric": r["metric"],
                    "generator": r["generator"], "reference_set": r["reference_set"], "auc": r["auc"],
                    "interval": r["interval"], "p_raw": r["share_at_or_below_null"]}
                   for r in rows if "share_at_or_below_null" in r]
    not_est = {}
    for r in rows:
        if r.get("status") == "not_estimable":
            not_est.setdefault(r["metric"], {})[f"{r['reference_set']}/{r['generator']}"] = r["n_unknown"]
    secondary = {"songs": summary, "recorded": rec_out, "headline": ["composite"] + HEADLINE,
                 "headline_source": "research ruling 2026-12-06 (docs/lab/paper/v2/deviation-log.md, E59 (2))",
                 "headline_not_estimable": not_est,
                 "prompt_clusters": {p: v["prompts"] for p, v in rec_out.items() if isinstance(v, dict) and "prompts" in v},
                 "prompt_cluster_notes": [v["prompts_note"] for v in rec_out.values()
                                          if isinstance(v, dict) and "prompts_note" in v],
                 "permutation": "not_computed: a two-sample label permutation of AUC = 0.5 is not a validated method; "
                                "the bootstrap AUC intervals carry the same information (deviation D4)",
                 "composite_by_generator": comp}
    primary_units = [c for c in coverage if c["set"] in ("songs",) + GENERATORS]
    bad = [c for c in primary_units if c["status"] != "observed"]
    observed = [i for i in items + controls if i["status"] == "observed"]
    if bad:
        return {"outcome": "not_estimable", "reason": f"{len(bad)} of {len(primary_units)} songs and controls not "
                "observed", "coverage": coverage, "secondary": secondary, "secondaries": secondaries}
    if any(i["composite"] is None for i in observed):
        n = sum(i["composite"] is None for i in observed)
        return {"outcome": "not_estimable", "reason": f"no composite in the studio analysis of {n} of {len(observed)} "
                "items (`studio analyze` of this build reports none; deviation D2)",
                "coverage": coverage, "secondary": secondary, "secondaries": secondaries}
    binding = max(GENERATORS, key=lambda g: comp[g]["share_at_or_below_null"])
    p = comp[binding]["share_at_or_below_null"]
    below = [g for g in GENERATORS if comp[g]["interval"][1] < 0.5]
    if below:
        outcome = "contrary"
    elif p < 0.05 and all(comp[g]["auc"] > NULL_AUC for g in GENERATORS):
        outcome = "support"
    else:
        outcome = "null"
    res = {"outcome": outcome,
           "primary": {"metric": "composite AUC of the R6-004 songs over each trivial generator (claimed direction: "
                                 "higher), one-sided bootstrap test of AUC <= 0.75; intersection-union",
                       "estimate": comp[binding]["auc"], "interval": comp[binding]["interval"], "p_raw": p,
                       "binding_generator": binding, "mde": MDE_AUC,
                       "by_generator": {g: {k: comp[g][k] for k in ("auc", "interval", "share_at_or_below_null",
                                                                   "n_ref", "n_ctrl")} for g in GENERATORS}},
           "secondary": secondary, "secondaries": secondaries, "coverage": coverage}
    if outcome == "contrary":
        res["reason"] = "a trivial generator outranks the songs on the composite: " + ", ".join(below)
    elif outcome == "null":
        res["reason"] = f"composite not shown above 0.75 against {binding} (raw p {p})"
    return res
