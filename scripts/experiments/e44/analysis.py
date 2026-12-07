"""E44 effective number of metrics on untouched realisations (MG-801, R6-149): registered analysis, run by
run_experiment.py (outside ctest).

Weight census (no family, no p). `midigenesis_ws studio validity matrix` realises each of the 24 R6-004 songs at the
run seeds 20261203..20261207 with each of the four engine families of MG-897 (`--engine-family declared|primary|
alternate|contrast`, rules in docs/lab/engineering/rounds/round6/contracts/engine-families.md): 24 x 5 x 4 = 480
untouched realisations, no planted levels, default engine mode; each returns one value per tabulated metric. The unit
is the song (24 clusters); per family the result reports the distinct realisations (piece sha256) and the cells that
were substituted, stayed declared, fell back or are authored (theme or phrase). The MG-718 toolkit gives the Spearman matrix over realisations (pairwise deletion; a metric unknown on more
than 20% of realisations, or constant, is left out and listed), its eigenvalues and the participation ratio, the
primary, with a two-stage song-cluster percentile bootstrap interval (MG-721 `cluster_bootstrap_ci`, 10,000 resamples,
seed 20261203). The bootstrap uses `fast_ratio`, the same ratio as k^2 / sum of squared matrix entries (the matrix has
a unit diagonal, so the eigenvalue sum is k and the sum of squared eigenvalues is the squared Frobenius norm); the test
keeps it equal to the toolkit.

Chore C19 (research pre-run row 2026-12-07, 6894a4a52): a runner census per family and song, from the product's
`engine_family` block: cells on the family's own engine (`own_engine`) and fallback cells with the refusing engine and
its diagnostic (`fallbacks`); duplicate realisations (equal `notes_sha256` to another family's realisation of the same
song and seed) and the distinct realisations out of 480; a family with no cell on its own engine anywhere is reported as
"collapsed to fallback" (chore C29: only when its fallback rows account for its cells, otherwise "kept declared (no
own-engine pick)"), never as an independent family. Fallback cells stay in the registered primary. An exploratory
sensitivity, labelled as such, recomputes the effective number with duplicate realisations removed (one kept per song,
seed and note hash) with the same song-cluster bootstrap; it never replaces the primary.

Outcome: support (descriptive estimate) unless the duplicated-metric control does not cluster (void), the command is
missing, or fewer than 2 songs or 2 metrics remain (not_estimable). E44 never moves a claim.
"""
import json
import math
import operator

import corpus
import stats

SONGS = "tests/fixtures/r6/main/songs"   # the 24 R6-004 songs
SEEDS = (20261203, 20261204, 20261205, 20261206, 20261207)
FAMILIES = ("declared", "primary", "alternate", "contrast")   # MG-897 contract, fixed before any E44 run
FAMILY_COUNTS = ("engine_cells", "substituted", "kept_declared", "fallback", "authored_cells", "own_engine")
COLLAPSED = "collapsed to fallback"   # chore C29: only when the fallback rows account for the family's cells
KEPT = "kept declared (no own-engine pick)"   # no own-engine cell, and the fallback rows do not account for the cells
DEDUP_LABEL = "exploratory sensitivity (duplicate realisations removed); never replaces the primary"
SEED = 20261203
RESAMPLES = stats.BOOTSTRAP_RESAMPLES
NULL_SHUFFLES = 1000
PLAN_SEED = 20261203
CONTROL = "control.duplicate"
TIMEOUT = 300
NAN = float("nan")
DEVIATIONS = [
    "E44 method note: the four engine families are the rules of MG-897 (docs/lab/engineering/rounds/round6/contracts/"
    "engine-families.md, fixed before any E44 run): declared, primary, alternate and contrast; 24 songs x 5 seeds x 4 "
    "families = 480 realisations in 24 song clusters (MG-801's earlier 120-realisation mismatch no longer applies).",
    "E44 method note: `studio validity matrix` tabulates the registered metrics that are one number per realisation; "
    "the result reports its column count beside the registry size.",
    "E44 method note: the column-shuffle null uses 1,000 shuffles (seed 20261203) and the duplicated-metric control "
    "copies the first kept metric by name; the entry fixes neither.",
    "E44 method note: the recorded-plan stratum is a point estimate (no interval): plans cluster by prompt and the "
    "entry asks only for its effective number beside the primary.",
    "E44 method note: the bootstrap computes the participation ratio as k^2 over the sum of squared matrix entries, "
    "equal to the eigenvalue form (unit diagonal); research.r6_e44 keeps it equal to the toolkit.",
]


def required(obj, name, where):
    """Chore C29: a key the studio always writes (src/cli/studio_validity.cpp familyJson: engine_family at 450 with
    --engine-family, its counts at 393-399 with own_engine at 399, fallbacks at 410, notes_sha256 at 411); a missing
    one is a runner failure (the analysis raises, run_experiment records not_run), never a default."""
    if not isinstance(obj, dict) or name not in obj:
        raise KeyError(f"studio validity matrix {where}: engine_family output has no {name}")
    return obj[name]


def realise(ctx, path, seed, unit, family=None):
    """One realisation row: {unit, seed, family, status, piece_sha256, values, counts, manifest}."""
    extra = ["--engine-family", family] if family else []
    code, env = ctx.studio("release", "midigenesis_ws", ["validity", "matrix", "--input", str(path), "--seed", str(seed)]
                           + extra, timeout=TIMEOUT)
    res = (env or {}).get("result") if code == 0 else None
    row = {"unit": unit, "seed": seed, "family": family}
    key = f"{unit}|{seed}" + (f"|{family}" if family else "")
    if res is None or not res.get("pieces"):
        if code is None or code == 1 or env is None:
            ctx.exclude(key, "timeout" if code is None else f"crash exit {code}")
            return dict(row, status="excluded")
        return dict(row, status=f"refused exit {code}")
    piece = res["pieces"][0]
    fam = required(res, "engine_family", key) if family else {}  # printed only with --engine-family (recorded plans: none)
    need = (lambda k: required(fam, k, key)) if family else fam.get
    return dict(row, status="observed", piece_sha256=piece.get("piece_sha256"),
                counts={k: need(k) for k in FAMILY_COUNTS}, fallbacks=need("fallbacks") if family else [],
                notes_sha256=need("notes_sha256"),
                values=dict(zip(res.get("columns") or [], piece.get("values") or [])),
                skipped=res.get("skipped") or [], manifest=res.get("manifest") or {})


def table_of(rows, metrics):
    """Toolkit table {metric: {row index: value}} (a duplicated row keeps its own key)."""
    return {m: {i: r.get(m) for i, r in enumerate(rows)} for m in metrics}


def known(v):
    return v is not None and isinstance(v, (int, float)) and math.isfinite(v)


def fast_ratio(rows, metrics):
    """Participation ratio k^2 / sum(rho^2) with the toolkit's exclusions and pairwise deletion: complete columns are
    ranked once and correlated as dot products of standardised mid-ranks; a pair with an incomplete column uses the
    toolkit's `spearman` on the common rows; an undefined rho counts 0, as in `effective_number`."""
    n = len(rows)
    if n == 0:
        return NAN
    full, raw, part = [], [], []
    for m in metrics:
        col = [r.get(m) for r in rows]
        have = [(i, float(v)) for i, v in enumerate(col) if known(v)]
        if 1.0 - len(have) / n > stats.MAX_UNKNOWN_SHARE or len({v for _, v in have}) < 2:
            continue
        if len(have) == n:
            rk = stats._ranks([v for _, v in have])
            mu = sum(rk) / n
            z = [x - mu for x in rk]
            norm = math.sqrt(sum(x * x for x in z))
            full.append([x / norm for x in z])
            raw.append(dict(have))
        else:
            part.append(dict(have))
    k = len(full) + len(part)
    if k == 0:
        return NAN
    ss = float(k)
    for i, zi in enumerate(full):
        for zj in full[i + 1:]:
            r = sum(map(operator.mul, zi, zj))
            ss += 2.0 * r * r
    for i, a in enumerate(part):
        for b in raw + part[i + 1:]:
            common = sorted(set(a) & set(b))
            r = stats.spearman([a[s] for s in common], [b[s] for s in common]) if len(common) >= 2 else NAN
            if not math.isnan(r):
                ss += 2.0 * r * r
    return k * k / ss


def control_column(values):
    """The duplicated-metric control: the source column entered again."""
    return dict(values)


def block(names, rho, eff=None):
    """Matrix block: eigenvalue profile, components at 80% and 90%, Kaiser count, clusters, partners."""
    eff = eff or stats.effective_number(names, rho)
    eig = eff["eigenvalues"]
    total, run, comp = sum(eig), 0.0, {}
    for i, v in enumerate(eig):
        run += v
        for cut in (0.8, 0.9):
            if cut not in comp and total > 0 and run / total >= cut - 1e-12:
                comp[cut] = i + 1
    partners = {m: [names[j] for j in range(len(names)) if j != i and not math.isnan(rho[i][j]) and
                    abs(rho[i][j]) >= stats.REDUNDANT_RHO] for i, m in enumerate(names)}
    return {"eigenvalues": eig, "participation_ratio": eff["participation_ratio"], "kaiser": eff["kaiser"],
            "components_80": comp.get(0.8), "components_90": comp.get(0.9),
            "clusters": [list(c) for c in stats.clusters_at(names, rho) if len(c) > 1],
            "n_clusters": eff["clusters_08"], "partners": {m: p for m, p in partners.items() if p}}


def rand_index(names, a, b):
    """Share of metric pairs together in both clusterings or apart in both (names common to both)."""
    la = {m: i for i, c in enumerate(a) for m in c}
    lb = {m: i for i, c in enumerate(b) for m in c}
    ms = [m for m in names if m in la and m in lb]
    pairs = [(x, y) for i, x in enumerate(ms) for y in ms[i + 1:]]
    if not pairs:
        return None
    return sum((la[x] == la[y]) == (lb[x] == lb[y]) for x, y in pairs) / len(pairs)


def shuffle_null(rows, metrics):
    rng, vals = stats.RandomStream(SEED), []
    cols = {m: [r.get(m) for r in rows] for m in metrics}
    for _ in range(NULL_SHUFFLES):
        perm = {}
        for m in metrics:
            c = list(cols[m])
            for i in range(len(c) - 1, 0, -1):   # Fisher-Yates
                j = rng.below(i + 1)
                c[i], c[j] = c[j], c[i]
            perm[m] = c
        v = fast_ratio([{m: perm[m][i] for m in metrics} for i in range(len(rows))], metrics)
        if not math.isnan(v):
            vals.append(v)
    q = (lambda p: stats.quantile7(vals, p)) if vals else (lambda p: None)
    return {"shuffles": NULL_SHUFFLES, "defined": len(vals), "median": q(0.5), "p2_5": q(0.025), "p97_5": q(0.975),
            "seed": SEED}


def recorded_plans(ctx, columns):
    """The recorded-plan stratum (R6-220 loader), analysed apart and never pooled."""
    label = "recorded LLM plans, each re-realised once (plans X8 already analysed)"
    try:
        missing = corpus.missing_local_sources(ctx.root)
        if missing:
            return {"status": "not_estimable", "label": label, "missing_sources": missing,
                    "reason": f"recorded sources absent from this checkout ({len(missing)})"}
        cells = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    except (OSError, ValueError, corpus.LoaderError) as e:
        return {"status": "not_estimable", "label": label, "reason": f"corpus not readable: {type(e).__name__}"}
    rows, plans = [], []
    for r in sorted((r for r in cells if r["grade"] == "bindable"), key=lambda r: r["id"]):
        row = realise(ctx, ctx.root / r["plan_file"], PLAN_SEED, f"plan:{r['id']}")
        plans.append({"id": r["id"], "arm": r["arm"], "provider": r["provider"], "label": r["label"],
                      "status": row["status"]})
        if row["status"] == "observed":
            rows.append(row["values"])
    mat = stats.correlation_matrix(table_of(rows, columns)) if rows else {"metrics": []}
    if len(rows) < 2 or len(mat["metrics"]) < 2:
        return {"status": "not_estimable", "label": label, "plans": plans,
                "reason": f"{len(rows)} plan(s) realised, {len(mat['metrics'])} metric(s) kept"}
    return dict(block(mat["metrics"], mat["rho"]), status="observed", label=label, plans=plans, n_plans=len(rows),
                excluded=mat["excluded"])


def family_report(reals, obs, n_songs):
    """Design check and per-family coverage (MG-897): rows planned and observed, song clusters, distinct realisations
    (piece sha256) and the summed cell counts; nothing is dropped or re-picked."""
    per = {}
    for f in FAMILIES:
        rows = [r for r in obs if r["family"] == f]
        counts = {k: sum((r.get("counts") or {}).get(k) or 0 for r in rows) for k in FAMILY_COUNTS}
        per[f] = dict(counts, observed=len(rows), planned=sum(r["family"] == f for r in reals),
                      distinct_realisations=len({r["piece_sha256"] for r in rows}),
                      per_song={u: {k: sum((r.get("counts") or {}).get(k) or 0 for r in rows if r["unit"] == u)
                                    for k in ("kept_declared", "fallback", "authored_cells")}
                                for u in sorted({r["unit"] for r in rows})})
    return {"families": list(FAMILIES), "seeds": list(SEEDS), "songs": n_songs,
            "planned_rows": len(reals), "expected_rows": n_songs * len(SEEDS) * len(FAMILIES),
            "observed_rows": len(obs), "clusters": len({r["unit"] for r in obs}), "per_family": per,
            "census": census(obs)}


def dup_keys(obs):
    """(unit, seed, notes_sha256) realised by more than one family (a missing hash is never a duplicate)."""
    seen = {}
    for r in obs:
        if r.get("notes_sha256"):
            seen.setdefault((r["unit"], r["seed"], r["notes_sha256"]), set()).add(r["family"])
    return {k: v for k, v in seen.items() if len(v) > 1}


def census(obs):
    """Chore C19: per family and song, own-engine and fallback cells (refusing engine, diagnostic), duplicate
    realisations, distinct realisations of the total, and the families collapsed to fallback."""
    dups = dup_keys(obs)
    fams = {}
    for f in FAMILIES:
        rows = [r for r in obs if r["family"] == f]
        songs = {}
        for r in rows:
            s = songs.setdefault(r["unit"], {"own_engine": 0, "fallback_cells": 0, "refusals": {}, "duplicates": 0})
            s["own_engine"] += r["counts"]["own_engine"]
            s["fallback_cells"] += len(r["fallbacks"])
            for fb in r["fallbacks"]:
                key = f"{fb.get('refusing_engine')} [{fb.get('diagnostic')}]"
                s["refusals"][key] = s["refusals"].get(key, 0) + 1
            s["duplicates"] += (r["unit"], r["seed"], r.get("notes_sha256")) in dups
        own = sum(s["own_engine"] for s in songs.values())
        fb_rows = sum(s["fallback_cells"] for s in songs.values())
        # the family's picks: its engine cells less those it kept declared; collapsed only when fallback rows fill them
        picks = sum(r["counts"]["engine_cells"] - r["counts"]["kept_declared"] for r in rows)
        status = "own engine" if not rows or own else COLLAPSED if fb_rows and fb_rows == picks else KEPT
        fams[f] = {"own_engine": own, "fallback_cells": fb_rows,
                   "duplicate_realisations": sum(s["duplicates"] for s in songs.values()),
                   "no_contrast_songs": sorted(u for u, s in songs.items() if s["own_engine"] == 0),
                   "status": status, "per_song": songs}
    hashed = [r for r in obs if r.get("notes_sha256")]
    return {"per_family": fams, "collapsed": [f for f in FAMILIES if fams[f]["status"] == COLLAPSED],
            "kept_declared": [f for f in FAMILIES if fams[f]["status"] == KEPT],
            "realisations": len(obs), "hashed": len(hashed),
            "distinct": len({(r["unit"], r["seed"], r["notes_sha256"]) for r in hashed}),
            "duplicate_groups": [{"unit": u, "seed": s, "families": sorted(v)} for (u, s, _), v in sorted(dups.items())],
            "note": "fallback cells stay in the registered primary; duplicates are equal realised-note hashes "
                    "(notes_sha256) of two families on the same song and seed"}


def dedup_sensitivity(obs, columns):
    """Chore C19, exploratory: the effective number with duplicate realisations removed (one kept per song, seed and
    note hash, first in family order), same song-cluster bootstrap (RESAMPLES, SEED)."""
    kept, seen = [], set()
    for r in obs:
        k = (r["unit"], r["seed"], r.get("notes_sha256") or (r["family"],))
        if k not in seen:
            seen.add(k)
            kept.append(r)
    by_song = {}
    for r in kept:
        by_song.setdefault(r["unit"], []).append(r["values"])
    mat = stats.correlation_matrix(table_of([r["values"] for r in kept], columns))
    if len(by_song) < 2 or len(mat["metrics"]) < 2:
        return {"label": DEDUP_LABEL, "status": "not_estimable", "n_realisations": len(kept)}
    eff = stats.effective_number(mat["metrics"], mat["rho"])
    boot = stats.cluster_bootstrap_ci([by_song[s] for s in sorted(by_song)], lambda rows: fast_ratio(rows, columns),
                                      RESAMPLES, SEED, 0.95, "participation_ratio")
    return {"label": DEDUP_LABEL, "status": "observed", "estimate": eff["participation_ratio"],
            "interval": boot["interval"], "resamples": RESAMPLES, "seed": SEED, "n_realisations": len(kept),
            "removed": len(obs) - len(kept), "n_metrics": len(mat["metrics"])}


def clean(x):
    if isinstance(x, float) and math.isnan(x):
        return None
    if isinstance(x, list):
        return [clean(v) for v in x]
    return x


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    if "validity matrix" not in {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}:
        ctx.check("catalog", "missing", "validity matrix")
        return {"outcome": "not_estimable", "reason": "midigenesis_ws (release) has no studio validity matrix",
                "coverage": [{"arm": "catalog", "status": "missing validity matrix"}]}
    songs = sorted((ctx.root / SONGS).glob("*.mgl"))
    reals = [realise(ctx, p, s, p.stem, f) for p in songs for s in SEEDS for f in FAMILIES]
    (ctx.out_dir / "realisations.json").write_text(json.dumps(
        [{k: r.get(k) for k in ("unit", "seed", "family", "status", "piece_sha256", "notes_sha256", "counts", "fallbacks",
                                "values")} for r in reals],
        indent=1, sort_keys=True), encoding="utf-8")
    coverage = [{"arm": f"{r['unit']}|{r['seed']}|{r['family']}", "status": r["status"]} for r in reals]
    obs = [r for r in reals if r["status"] == "observed"]
    by_song = {}
    for r in obs:
        by_song.setdefault(r["unit"], []).append(r["values"])
    columns = sorted({m for r in obs for m in r["values"]})
    mat = stats.correlation_matrix(table_of([r["values"] for r in obs], columns)) if obs else {"metrics": []}
    names = mat["metrics"]
    if len(by_song) < 2 or len(names) < 2:
        return {"outcome": "not_estimable", "coverage": coverage,
                "reason": f"{len(by_song)} song(s) and {len(names)} metric(s) remain (2 of each needed)"}
    (ctx.out_dir / "matrix.json").write_text(json.dumps(
        {"metrics": names, "rho": [clean(r) for r in mat["rho"]], "n": mat["n"]}, sort_keys=True), encoding="utf-8")

    src = names[0]
    rows_c = [dict(r["values"]) for r in obs]
    dup = control_column({i: r.get(src) for i, r in enumerate(rows_c)})
    for i, r in enumerate(rows_c):
        r[CONTROL] = dup.get(i)
    mat_c = stats.correlation_matrix(table_of(rows_c, columns + [CONTROL]))
    ix = {m: i for i, m in enumerate(mat_c["metrics"])}
    rho_c = mat_c["rho"][ix[src]][ix[CONTROL]] if src in ix and CONTROL in ix else NAN
    together = any(src in c and CONTROL in c for c in stats.clusters_at(mat_c["metrics"], mat_c["rho"]))
    control = {"metric": src, "rho": clean(rho_c), "clustered": together,
               "holds": together and not math.isnan(rho_c) and abs(abs(rho_c) - 1.0) <= 1e-12}
    if not control["holds"]:
        return {"outcome": "not_estimable", "coverage": coverage, "secondary": {"control": control},
                "reason": f"duplicated-metric control did not cluster ({src}: rho {control['rho']}); the analysis is void"}

    eff = stats.effective_number(names, mat["rho"])
    main = block(names, mat["rho"], eff)
    clusters = [list(c) for c in stats.clusters_at(names, mat["rho"])]
    boot = stats.cluster_bootstrap_ci([by_song[s] for s in sorted(by_song)], lambda rows: fast_ratio(rows, columns),
                                      RESAMPLES, SEED, 0.95, "participation_ratio")
    stability = []
    for s in SEEDS:
        rows = [r["values"] for r in obs if r["seed"] == s]
        m_s = stats.correlation_matrix(table_of(rows, columns)) if len(rows) >= 2 else {"metrics": []}
        if len(m_s["metrics"]) < 2:
            stability.append({"seed": s, "n": len(rows), "clusters": None, "rand_index": None})
            continue
        cl = [list(c) for c in stats.clusters_at(m_s["metrics"], m_s["rho"])]
        stability.append({"seed": s, "n": len(rows), "clusters": sum(len(c) > 1 for c in cl),
                          "rand_index": rand_index(names, clusters, cl)})
    man = next((r["manifest"] for r in obs if r.get("manifest")), {})
    skipped = sorted({m for r in obs for m in r.get("skipped") or []})
    secondary = dict(main, excluded=mat["excluded"], control=control,
                     null=shuffle_null([r["values"] for r in obs], columns),
                     stability=stability, stability_note="cross-referenced to E09; never replaces it",
                     recorded_plans=recorded_plans(ctx, columns), product_skipped=skipped,
                     bootstrap_estimate_fast=boot["estimate"],
                     fast_minus_toolkit=boot["estimate"] - eff["participation_ratio"])
    secondary.pop("participation_ratio")
    secondary["families"] = family_report(reals, obs, len(songs))
    secondary["dedup_sensitivity"] = dedup_sensitivity(obs, columns)
    return {"outcome": "support",
            "primary": {"metric": "participation ratio of the Spearman matrix over untouched realisations",
                        "estimate": eff["participation_ratio"], "interval": boot["interval"], "level": 0.95,
                        "method": "cluster_bootstrap_ci (songs, then realisations)", "resamples": RESAMPLES,
                        "seed": SEED, "undefined": boot.get("undefined"), "n_metrics": len(names),
                        "n_columns": len(columns), "n_registry": man.get("metric_registry_size"),
                        "n_realisations": len(obs), "n_songs": len(by_song),
                        "n_distinct": secondary["families"]["census"]["distinct"],
                        "mde": "not_applicable: descriptive census (no test)"},
            "secondary": secondary, "coverage": coverage}
