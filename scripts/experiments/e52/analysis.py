"""E52 key-estimation accuracy, agreement and chord-map circularity (MG-809, R6-180): registered analysis, run by
run_experiment.py.

Data: the R6-176 key passages (K1-K6 x 2, 4, 8 bars x 24 cells x 10 variants = 4,320) and contradiction cases of the
test split, built with validity.make_item (the same bytes as validity.generate) and checked against the frozen group
hashes. Product estimators, all through `midigenesis_ws studio theory key --input <passage MGL, or SMF without one>`:
notes_only (KK, bass 2.0), notes_only with bass 1.0, notes_only Temperley, notes_only Albrecht-Shanahan (refused by
the product until MG-876: probed once, then listed as refused) and shipped (KK, bass 2.0, final-root boost). In-process:
the frozen reference key finder (KK, bass 1.0 by its definition) and a most-frequent-pitch-class baseline.
Correctness follows theory definitions section 12 (the key in `acceptable`; a tie counts when any tied key is
acceptable; null only when nothing is acceptable).
Primary: notes_only exact accuracy on K1 at 8 bars (n = 240): Wilson 95%, seed-cluster percentile bootstrap (cluster =
variant), raw p of the one-sided exact binomial test against 0.90, MDE at 80% power. Outcome: support when p < 0.05
and accuracy > 0.90; contrary when the Wilson upper bound < 0.90 or the notes_only chord-following upper bound > 0.10;
else null. Secondaries are descriptive except the two exact McNemar raw p values (registry ids E52.secondary.*).
The exact binomial tail and Cohen's kappa are computed here until MG-721 validates `exact_binomial` and `cohen_kappa`
(the run of record compares them).
"""
import importlib.util
import json
import math
from pathlib import Path

import stats
import validity

# C13 (amendment (h), docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1
# table; the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered.
RAW_TABLE_NOT_REPRESENTABLE = (
    "binomial exact accuracy of the notes-only estimator on K1 at 8 bars against 0.90 (exact one-sided "
    "binomial test); no paired units"
)

ESTIMATORS = {  # product estimators: `studio theory key` options
    "notes_only": ["--mode", "notes_only", "--profile", "kk", "--bass-weight", "2"],
    "notes_only_bass1": ["--mode", "notes_only", "--profile", "kk", "--bass-weight", "1"],
    "notes_only_temperley": ["--mode", "notes_only", "--profile", "temperley", "--bass-weight", "2"],
    "notes_only_as": ["--mode", "notes_only", "--profile", "as", "--bass-weight", "2"],
    "shipped": ["--mode", "shipped", "--profile", "kk", "--bass-weight", "2"],
}
LOCAL = ["reference", "baseline"]
SPLIT = "test"
PRIMARY_CLASS, PRIMARY_BARS = "K1", 8
BAR_P0, ALPHA, POWER = 0.90, 0.05, 0.80
FOLLOW_BAR = 0.10  # notes_only chord-following Wilson upper bound (secondary check)
CREDIT = {"exact": 1.0, "fifth": 0.5, "relative": 0.3, "parallel": 0.2}
RESAMPLES, BOOT_SEED = 10000, 20261203
LIMIT = None  # passages per class/length or contradiction case (None = all; a bounded dry run sets 2)


def reference():
    path = Path(validity.__file__).resolve().parent / "theory_reference" / "theory_reference.py"
    spec = importlib.util.spec_from_file_location("e52_theory_reference", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def materialise(ctx):
    """({name: bytes} of the key and contradiction passages, [groups that differ from the frozen hashes])."""
    if SPLIT == "dev":
        d = ctx.root / validity.FIXTURES / "dev"
        return {p.name: p.read_bytes() for p in sorted(d.iterdir()) if p.name.startswith(("key-", "contra-"))}, []
    manifest = json.loads((ctx.root / validity.FIXTURES / "manifest.json").read_text(encoding="utf-8"))
    defs, files, groups = validity.definitions_sha(), {}, {}
    for index, (kind, params) in enumerate(validity.plan_split(SPLIT)):
        if kind in ("key", "contradiction"):
            out, group = validity.make_item(SPLIT, index, kind, params, defs)
            files.update(out)
            groups.setdefault(group, []).extend(sorted(out))
    bad = [g for g, ps in groups.items() if manifest[SPLIT]["groups"].get(g, {}).get("sha256") !=
           validity.set_hash({p: validity.sha256(files[p]) for p in ps})]
    return files, bad


def as_key(k):
    """(tonic, mode) from a product {tonic, mode} or reference {tonic_pc, mode} object; None for null."""
    if not isinstance(k, dict):
        return None
    return (k.get("tonic", k.get("tonic_pc")) % 12, k["mode"])


def product_key(env):
    """(key, tied keys) from a `theory key` envelope."""
    r = ((env or {}).get("result") or {}).get("key") or {}
    key = as_key(r.get("key"))
    tied = [as_key(t) for t in r.get("tied_keys") or []] if r.get("tied") else []
    return key, tied


def baseline(doc):
    """Most-frequent pitch class by duration as tonic, major (lowest pitch class on a tie); None without notes."""
    x = [0] * 12
    for v in doc["voices"]:
        for n in v["notes"]:
            x[n["pitch"] % 12] += n["dur"]
    return (x.index(max(x)), "major") if max(x) > 0 else None


def correct(key, tied, acceptable):
    acc = {(a["tonic_pc"] % 12, a["mode"]) for a in acceptable}
    if not acc:
        return key is None
    return any(k in acc for k in ([key] + list(tied)) if k is not None)


def relation(key, target):
    """exact | fifth | relative | parallel | other, of an estimate to a major/minor target key."""
    if key is None or target is None:
        return "other"
    (t, m), (u, n) = key, target
    if (t, m) == (u, n):
        return "exact"
    if m == n and (t - u) % 12 in (5, 7):
        return "fifth"
    if m != n and t == u:
        return "parallel"
    if (m, n) == ("minor", "major") and t == (u + 9) % 12 or (m, n) == ("major", "minor") and t == (u + 3) % 12:
        return "relative"
    return "other"


def upper_tail(k, n, p):
    """P(X >= k) for X ~ Binomial(n, p) (local exact binomial until MG-721)."""
    if k <= 0:
        return 1.0
    if k > n:
        return 0.0
    if p >= 1.0:
        return 1.0
    lp, lq = math.log(p), math.log1p(-p)
    return min(1.0, sum(math.exp(math.lgamma(n + 1) - math.lgamma(i + 1) - math.lgamma(n - i + 1) + i * lp +
                                 (n - i) * lq) for i in range(k, n + 1)))


def mde_binomial(n):
    """Smallest accuracy gain over BAR_P0 the one-sided exact test detects with POWER at alpha ALPHA."""
    crit = next((k for k in range(n + 1) if upper_tail(k, n, BAR_P0) <= ALPHA), None)
    if crit is None:
        return None
    lo, hi = BAR_P0, 1.0
    if upper_tail(crit, n, hi) < POWER:
        return None
    for _ in range(60):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if upper_tail(crit, n, mid) < POWER else (lo, mid)
    return hi - BAR_P0


def kappa(pairs):
    """Cohen's kappa of two raters over categorical (a, b) pairs (local until MG-721's validated cohen_kappa)."""
    n = len(pairs)
    if not n:
        return float("nan")
    cats = {c for ab in pairs for c in ab}
    po = sum(a == b for a, b in pairs) / n
    pe = sum((sum(a == c for a, _ in pairs) / n) * (sum(b == c for _, b in pairs) / n) for c in cats)
    return 1.0 if pe == 1 else (po - pe) / (1 - pe)


def rate(k, n):
    lo, hi = stats.wilson(k, n)
    return {"k": k, "n": n, "rate": k / n if n else None, "interval": [lo, hi]}


def clean(x):
    """Undefined values as null: run files are strict JSON."""
    if isinstance(x, float) and x != x:
        return None
    if isinstance(x, dict):
        return {k: clean(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [clean(v) for v in x]
    return x


def analyze(ctx):
    return clean(scored_result(ctx))


def passages(files):
    out, taken = [], {}
    for name in sorted(n for n in files if n.endswith(".label.json")):
        lab = json.loads(files[name])
        if lab["kind"] not in ("key", "contradiction"):
            continue
        con = lab["construction"]
        cls = con["key_class"] if lab["kind"] == "key" else con["case"]
        cell = (cls, lab["length_bars"])
        taken[cell] = taken.get(cell, 0) + 1
        if LIMIT is not None and taken[cell] > LIMIT:
            continue
        out.append(lab)
    return out


def scored_result(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    ids = {c.get("id") for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    if "theory key" not in ids:
        ctx.check("theory_key_command", "missing", "no studio theory key in this build (MG-757)")
        return {"outcome": "not_estimable", "reason": "no `studio theory key` (MG-757) in this build",
                "coverage": [{"unit": "all passages", "status": "no_theory_key_command"}]}
    files, bad = materialise(ctx)
    if bad:
        return {"outcome": "not_estimable", "reason": f"{len(bad)} fixture group(s) differ from the frozen hashes",
                "coverage": [{"unit": g, "status": "fixture_mismatch"} for g in bad]}
    ref = reference()
    work = ctx.out_dir / "split"
    work.mkdir(parents=True, exist_ok=True)
    refused, coverage, rows = {}, [], []
    for lab in passages(files):
        pid, f = lab["passage_id"], lab["files"]
        src = f["mgl"] if f.get("mgl") and f["mgl"] in files else f["smf"]
        (work / src).write_bytes(files[src])
        doc = json.loads(files[f["notes"]])
        ev = lab["expected"][0]["evidence"]
        con = lab["construction"]
        row = {"passage": pid, "kind": lab["kind"], "length": lab["length_bars"],
               "class": con["key_class"] if lab["kind"] == "key" else "contradiction",
               "case": con.get("case"), "variant": con.get("variant", 0), "input": Path(src).suffix[1:],
               "acceptable": ev["acceptable"], "construction_key": as_key(lab.get("construction_key")),
               "notes_key": as_key(con.get("notes_key")), "chord_map_key": as_key(con.get("chord_map_key")),
               "estimates": {}}
        for name, opts in ESTIMATORS.items():
            if name in refused:
                continue
            c, env = ctx.studio("release", "midigenesis_ws", ["theory", "key", "--input", str(work / src)] + opts)
            err = ((env or {}).get("error") or {}).get("code")
            if c == 2 and err in ("key.unknown_option", "key.invalid_option"):
                refused[name] = err
                coverage.append({"unit": name, "status": f"refused: {err}"})
                continue
            if c != 0 or env is None or not env.get("ok"):
                ctx.exclude(f"{pid}|{name}", "timeout" if c is None else f"crash exit {c}")
                coverage.append({"unit": f"{pid}|{name}", "status": "excluded"})
                continue
            row["estimates"][name] = product_key(env)
        try:
            e = ref.estimate_key(ref.load_passage(doc, version=1)["voices"], profile="kk")
            row["estimates"]["reference"] = (as_key(e["key"]), [as_key(t) for t in e["tied_keys"]])
        except ref.InputError as exc:
            coverage.append({"unit": f"{pid}|reference", "status": f"refused: {exc}"})
        row["estimates"]["baseline"] = (baseline(doc), [])
        for name, (key, tied) in row["estimates"].items():
            target = row["notes_key"] or row["construction_key"]
            row.setdefault("scores", {})[name] = {
                "correct": correct(key, tied, row["acceptable"]),
                "tonic_correct": key is not None and row["construction_key"] is not None and
                key[0] == row["construction_key"][0],
                "relation": relation(key, target) if target and target[1] in ("major", "minor") else None,
                "follows_chord_map": (row["chord_map_key"] is not None and key == row["chord_map_key"] and
                                      key != row["notes_key"])}
        rows.append(row)
    with (ctx.out_dir / "per-passage.jsonl").open("w", encoding="utf-8") as out:
        for r in rows:
            out.write(json.dumps({k: v for k, v in r.items() if k != "estimates"} |
                                 {"estimates": {n: {"key": k, "tied": t} for n, (k, t) in r["estimates"].items()}},
                                 sort_keys=True) + "\n")
    names = [n for n in ESTIMATORS if n not in refused] + LOCAL
    for n in ESTIMATORS:
        if n not in refused:
            coverage.append({"unit": n, "status": "scored"})
    keyed = [r for r in rows if r["kind"] == "key"]
    contra = [r for r in rows if r["kind"] == "contradiction"]

    def acc(rs, name, field="correct"):
        hits = [r["scores"][name][field] for r in rs if name in r.get("scores", {})]
        return rate(sum(hits), len(hits))

    accuracy = {}
    for name in names:
        cells = {}
        for r in keyed:
            cells.setdefault(f"{r['class']}/{r['length']}", []).append(r)
        accuracy[name] = {c: acc(rs, name, "tonic_correct" if c.startswith("K4") else "correct")
                          for c, rs in sorted(cells.items())}
        if contra:
            accuracy[name]["contradiction"] = acc(contra, name)
    credit = {}
    for name in names:
        rel = [r["scores"][name]["relation"] for r in keyed + contra
               if name in r.get("scores", {}) and r["scores"][name]["relation"] is not None]
        credit[name] = {"n": len(rel), "score": sum(CREDIT.get(x, 0.0) for x in rel) / len(rel) if rel else None,
                        "relations": {x: rel.count(x) for x in sorted(set(rel))}}
    follow = {name: dict(acc(contra, name, "follows_chord_map"),
                         by_case={c: acc([r for r in contra if r["case"] == c], name, "follows_chord_map")
                                  for c in sorted({r["case"] for r in contra})})
              for name in names}
    kap = {}
    for a, b in (("shipped", "reference"), ("notes_only", "reference")):
        clusters = {}
        for r in keyed:
            if a in r["estimates"] and b in r["estimates"]:
                clusters.setdefault(r["variant"], []).append((r["estimates"][a][0], r["estimates"][b][0]))
        kap[f"{a}_vs_{b}"] = stats.cluster_bootstrap_ci(list(clusters.values()), kappa, RESAMPLES, BOOT_SEED, 0.95,
                                                         effect="cohen_kappa")

    def mcnemar(rs, sid):
        both = [r for r in rs if "notes_only" in r.get("scores", {}) and "shipped" in r.get("scores", {})]
        b = sum(r["scores"]["notes_only"]["correct"] and not r["scores"]["shipped"]["correct"] for r in both)
        c = sum(r["scores"]["shipped"]["correct"] and not r["scores"]["notes_only"]["correct"] for r in both)
        return {"id": sid, "test": "exact McNemar, two-sided, notes_only vs shipped", "n": len(both), "b": b, "c": c,
                "p_raw": stats.mcnemar_exact(b, c)}

    prim_rows = [r for r in keyed if r["class"] == PRIMARY_CLASS and r["length"] == PRIMARY_BARS]
    secondaries = [mcnemar(contra, "E52.secondary.mcnemar_contradiction"),
                   mcnemar(prim_rows, "E52.secondary.mcnemar_clear")]
    lengths = sorted({r["length"] for r in keyed})
    secondary = {"accuracy": accuracy, "partial_credit": credit, "chord_following": follow, "kappa": kap,
                 "shipped_clear": acc(prim_rows, "shipped") if "shipped" in names else None,
                 "length_curve": {n: {str(L): acc([r for r in keyed if r["class"] == PRIMARY_CLASS and
                                                   r["length"] == L], n) for L in lengths} for n in names},
                 "baseline": {"exact": acc(keyed, "baseline"), "tonic": acc(keyed, "baseline", "tonic_correct")},
                 "refused": refused,
                 "counts": {"key_passages": len(keyed), "contradiction_cases": len(contra)}}
    scored = [r["scores"]["notes_only"]["correct"] for r in prim_rows if "notes_only" in r.get("scores", {})]
    n, k = len(scored), sum(scored)
    achieved = {"arms": {name: sum(1 for r in rows if name in r.get("scores", {})) for name in names}}
    if not n:
        return {"outcome": "not_estimable", "reason": "no scored notes_only estimate on the clear class at "
                f"{PRIMARY_BARS} bars", "coverage": coverage or [{"unit": "primary", "status": "no_units"}],
                "secondary": secondary, "achieved": achieved}
    acc_p = k / n
    lo, hi = stats.wilson(k, n)
    clusters = {}
    for r in prim_rows:
        if "notes_only" in r.get("scores", {}):
            clusters.setdefault(r["variant"], []).append(1.0 if r["scores"]["notes_only"]["correct"] else 0.0)
    boot = stats.cluster_bootstrap_ci(list(clusters.values()), stats.mean, RESAMPLES, BOOT_SEED, 0.95,
                                      effect="accuracy")
    p_raw = upper_tail(k, n, BAR_P0)
    m = mde_binomial(n)
    fol = follow["notes_only"]
    if m is None:
        secondary["mde_note"] = (f"no attainable one-sided exact test at n = {n}: even accuracy 1 is not detected "
                                 f"with power {POWER}; mde is reported as the largest possible gain")
    res = {"primary": {"metric": f"notes_only (KK, bass 2.0) exact key accuracy, class {PRIMARY_CLASS} at "
                                 f"{PRIMARY_BARS} bars; one-sided exact binomial against {BAR_P0}",
                       "estimate": acc_p, "k": k, "n": n, "interval": [lo, hi], "interval_method": "wilson_ci",
                       "interval_bootstrap": boot, "interval_unit": "cluster:variant", "p_raw": p_raw,
                       "mde": m if m is not None else 1.0 - BAR_P0, "mde_unit": "accuracy above 0.90"},
           "secondaries": secondaries, "secondary": secondary, "coverage": coverage, "achieved": achieved}
    if hi < BAR_P0 or (fol["n"] and fol["interval"][1] > FOLLOW_BAR):
        res["outcome"] = "contrary"
        res["reason"] = (f"notes_only clear-class accuracy {acc_p:.4f} below {BAR_P0} (Wilson upper {hi:.4f})"
                         if hi < BAR_P0 else
                         f"notes_only follows the chord map (Wilson upper {fol['interval'][1]:.4f} > {FOLLOW_BAR})")
    elif p_raw < ALPHA and acc_p > BAR_P0:
        res["outcome"] = "support"
    else:
        res["outcome"] = "null"
        res["reason"] = f"notes_only clear-class accuracy {acc_p:.4f} not distinguished above {BAR_P0}"
    return res
