"""E39 specification curve over the final confirmatory primaries (MG-822, R6-128): registered analysis, run by
run_experiment.py. Descriptive census: no new run, no product binary, no provider.

1. The two planted controls (tests/r6/e39/controls/: a robust and a fragile raw table) go through the same path as the
   primaries; a control with the wrong label voids the run (outcome not_estimable, the entry's falsifier).
2. The primaries are exactly the members of the claim-reason families (`Cnn-Rn`) of the frozen multiplicity registry
   (R6-123), read at run time. For each `ENN.primary` the source's recorded result and its per-unit raw table
   (results/E-NN/raw.json, `mg.multiverse.raw/1`, sha256 listed in the source manifest's `raw_tables`) are read and
   hash-checked; anything missing or different makes that primary `not_run` in E39 with the reason (deviation D2).
   A source whose manifest declares `raw_tables` {"not_representable": reason} (chore C13) is listed as not covered
   with that reason (no label: mixed under M-2).
3. One declaration per primary with exactly E39's six dimensions and levels, the source's frozen level as
   `preregistered`; a dimension the source lists in `skipped` keeps only its frozen level and is listed as skipped.
   stats.specification_curve (MG-714) runs every specification (above 512 a stratified sample of 512, seed 20261203).
4. Per primary: same-sign share and label (robust >= 0.9, fragile < 0.5, mixed otherwise), the share with raw p < 0.05,
   the median effect and range, the most influential dimension and the outcome-class changes; curves/ENN.json and .svg.

The result carries no p-value and no adjusted value: the frozen outcome stays the source's, and the Holm-adjusted p of
R6-090 is copied read-only into frozen-beside.json (the runner refuses adjusted values in result.json; deviation D3).
Outcome (spec FR-010): not_estimable when a control is mislabelled (void) or no primary could be analysed; support
otherwise (a complete descriptive census); fragile labels never change the outcome.
"""
import hashlib
import json
import math
import re

import stats

CONTROLS = "tests/r6/e39/controls"
RESULTS = "docs/lab/engineering/rounds/round6/results"
REGISTRY = "scripts/experiments/multiplicity_registry.json"
VALIDATED = "scripts/experiments/validated_methods.json"
FAMILY_TABLE = "docs/lab/engineering/rounds/round6/evidence-release/family-table.json"
RESAMPLES = 1999
# E39's frozen dimensions and levels (docs/lab/round6/experiments-r6.md#e39), in stats.py's option names.
LEVELS = {"aggregation": ["seed_mean", "seed_median", "first_seed"], "zeros": ["drop", "pratt"],
          "exclusions": ["as_registered", "failures_as_failures"], "unknown": ["exclude", "pessimistic", "incomparable"],
          "test": ["wilcoxon", "sign", "permutation"], "interval": ["percentile", "cluster_percentile"]}
FAMILY = re.compile(r"C\d\d-R\d+")
# Chore C13 (amendment (h); docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md; research conditions of
# 2026-12-06). ZERO_SIGN: a frozen estimate within this of 0 has sign zero (never assigned by rounding).
ZERO_SIGN = 1e-12
# A primary without a runner yet whose registered form is known not to be representable (named with its reason).
NOT_REPRESENTABLE_PENDING = {
    "E32": "no runner on main yet; the registered primary (per-song recall against 0.8, one-sided cluster-level t test) "
           "is a level against a fixed value, not a signed paired difference"}
# A source whose frozen test is not an E39 level gets the level whose estimate is its estimand (the label uses the
# sign only).
SUBSTITUTE_TEST = {
    "E50": "permutation is a substitute test level: its estimate (mean of the code means) is the source's estimand; the "
           "source's p is the cluster-mean t test; the label depends on the sign only"}
ZEROS_NOTE = ("the frozen estimate and raw p are the source's (result.json, copied read-only to frozen-beside.json); "
              "the sources keep zero differences in the Hodges-Lehmann estimate and drop them in the Wilcoxon test, "
              "while MG-714 uses one zeros choice for both, so the preregistered specification (zeros pratt) "
              "reproduces the estimate and its p may differ from the source's; zero_differences counts them per "
              "primary")
M2_NOTE = "not covered: no label, counted as mixed under M-2"

DEVIATIONS = [
    "E39 D1: stats.py's validated dimension table (MG-714) had aggregation {seed_mean, seed_median} and interval "
    "{percentile, bca}; the entry freezes aggregation {seed mean, seed median, first seed only} and interval "
    "{percentile, cluster percentile}. MG-822 added first_seed and cluster_percentile with validation cases "
    "(governance.r6_multiverse); bca is not used. A cluster interval with fewer clusters than the validated minimum "
    "(validated_methods.json) is not estimable; the estimate, test and sign of that specification are unchanged.",
    "E39 D2: each source must store its per-unit raw table as results/E-NN/raw.json (mg.multiverse.raw/1 with the "
    "source's frozen level per dimension in `preregistered` and the non-applicable dimensions in `skipped`) and list its "
    "sha256 in manifest.json `raw_tables`; a source without one is not_run in E39 with the reason `no raw table`, and "
    "the result lists every such source.",
    "E39 D3: the Holm-adjusted p of R6-090 is shown beside each label in frozen-beside.json (read-only copy of "
    "family-table.json), not in result.json, whose runner check refuses any adjusted value.",
    "E39 D4: the seed rule 'one random.Random per cell, seeded from the cell id' is met by the validated curve's fixed "
    "seeds: every specification's bootstrap uses seed 20261203 and the stratified sample its own random.Random(20261203).",
    "E39 D5: the primary estimate is the median same-sign share over the labelled primaries (a descriptive summary; the "
    "per-primary shares and labels are the result) and the MDE is not applicable (census).",
]


def read_json(path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return None


def declaration(entry, key, raw, raw_sha256, min_clusters):
    """(declaration, skipped dimensions) or (None, reason)."""
    pre, skipped = raw.get("preregistered"), raw.get("skipped", [])
    if not isinstance(pre, dict) or not isinstance(skipped, list):
        return None, "raw table declares no preregistered levels"
    dims = []
    for name, options in LEVELS.items():
        level = pre.get(name)
        if name in skipped:
            dims.append({"name": name, "options": [level or options[0]], "preregistered": level or options[0]})
        elif level not in options:
            return None, f"frozen level {level!r} of {name} is not one of E39's levels"
        else:
            dims.append({"name": name, "options": list(options), "preregistered": level})
    if raw.get("reference"):
        dims.append({"name": "reference", "options": [raw["reference"]], "preregistered": raw["reference"]})
    decl = {"schema": "mg.multiverse.declaration/1", "entry": entry, "primary": key.replace(".", "_"),
            "dimensions": dims, "resamples": RESAMPLES, "raw_sha256": raw_sha256}
    if min_clusters:
        decl["min_clusters"] = min_clusters
    if "failure_value" in raw:
        decl["failure_value"] = raw["failure_value"]
    return decl, [d for d in LEVELS if d in skipped]


def spec_class(row, want):
    if row["estimate"] is None or not row["significant"]:
        return "null"
    return "support" if stats._sign(row["estimate"]) == want else "contrary"


def summarise(curve, skipped):
    s = curve["summary"]
    want = stats._sign(curve["frozen_estimate"])
    pre = next((r for r in curve["specifications"] if r["preregistered"]), None)
    base = spec_class(pre, want) if pre else None
    classes = [spec_class(r, want) for r in curve["specifications"]]
    return {"share": s["same_sign_share"], "label": s["label"], "n": s["n"], "n_full": curve["n_full"],
            "sampled": curve["sampled"], "not_estimable_specifications": s["not_estimable"],
            "significant_share": s["significant_share"], "median_effect": s["median_effect"],
            "effect_range": s["effect_range"], "most_influential_dimension": s["most_influential_dimension"],
            "label_changes": sum(c != base for c in classes) if base else None,
            "classes": {k: classes.count(k) for k in ("support", "null", "contrary")},
            "skipped_dimensions": skipped}


def zero_differences(decl, rows):
    """Units whose value under the preregistered specification is exactly zero (the pairs its zeros level drops or
    keeps). Chore C29: the units come from stats.analyse_specification itself, so the seed aggregation (mean, median or
    lowest seed), exclusions, unknown handling and failure value are the preregistered ones: the count is the units kept
    with zeros kept minus the units kept with zeros dropped. The old count always took the seed mean (or the first row)
    of the ok known rows, so a seed-median primary was miscounted."""
    pre = {name: chosen for name, (_, chosen) in stats.multiverse_dimensions(decl, rows).items()}
    kept = [stats.analyse_specification(rows, dict(pre, zeros=z, test="sign", interval="percentile"), decl, 1)["n_units"]
            for z in ("pratt", "drop")]
    return kept[0] - kept[1]


def analyse(entry, key, raw, raw_sha256, frozen, min_clusters, out_dir):
    """(summary, None) or (None, reason) for one primary or control; writes curves/<name>.json and .svg."""
    decl, info = declaration(entry, key, raw, raw_sha256, min_clusters)
    if decl is None:
        return None, info
    rows = raw.get("rows")
    problems = stats.validate_multiverse(decl, rows)
    if problems:
        return None, "raw table invalid: " + "; ".join(problems)
    zeros = zero_differences(decl, rows)  # chore C20: counted before the sign-zero branch, so that case carries it too
    if abs(frozen) <= ZERO_SIGN:
        return {"share": None, "label": "not_estimable", "reason": f"frozen estimate within {ZERO_SIGN:g} of zero "
                "(sign zero)", "skipped_dimensions": info, "zero_differences": zeros}, None
    curve = stats.specification_curve(decl, rows, frozen, "result.json")
    folder = out_dir / "curves"
    folder.mkdir(parents=True, exist_ok=True)
    (folder / f"{entry}.json").write_bytes((json.dumps(curve, indent=1, sort_keys=True, allow_nan=False) + "\n")
                                           .encode("utf-8"))
    (folder / f"{entry}.svg").write_bytes(stats.curve_svg(curve).encode("utf-8"))
    summ = dict(summarise(curve, info), zero_differences=zeros)
    if entry in SUBSTITUTE_TEST:
        summ["substitute_test_level"] = SUBSTITUTE_TEST[entry]
    return summ, None


def primaries(root):
    """[(entry, key)] of every member of a claim-reason family, in family then member order."""
    reg = read_json(root / REGISTRY) or {}
    out = []
    for fam, row in sorted((reg.get("families") or {}).items()):
        if FAMILY.fullmatch(fam):
            for key in row.get("members", []):
                if key not in [k for _, k in out]:
                    out.append((key.split(".")[0], key))
    return out


def source(root, entry):
    """(raw table, raw sha256, frozen estimate, frozen outcome, frozen raw p) or (None, reason)."""
    folder = root / RESULTS / f"E-{entry[1:]}"
    res, man = read_json(folder / "result.json"), read_json(folder / "manifest.json")
    why = ((man or {}).get("raw_tables") or {}).get("not_representable")
    if why is None and (res is None or man is None):
        why = NOT_REPRESENTABLE_PENDING.get(entry)
    if why:  # C13: declared by the source runner (or pending without one)
        return None, f"not representable: {why} ({M2_NOTE})"
    if res is None or man is None:
        return None, "no recorded run (result.json and manifest.json)"
    outcome, est = res.get("outcome"), (res.get("primary") or {}).get("estimate")
    if outcome in ("not_run", "not_estimable") or outcome is None:
        return None, f"frozen outcome {outcome} (no sign to agree with)"
    if not (isinstance(est, (int, float)) and not isinstance(est, bool) and math.isfinite(est)):
        return None, "frozen result has no numeric primary estimate"
    raw_path = folder / "raw.json"
    want = (man.get("raw_tables") or {}).get("raw.json")
    if not raw_path.is_file():
        return None, "no raw table"
    if not want:
        return None, "raw table not listed in the source manifest (raw_tables)"
    data = raw_path.read_bytes()
    got = hashlib.sha256(data).hexdigest()
    if got != want:
        return None, f"raw table sha256 {got} differs from the source manifest {want}"
    try:
        raw = json.loads(data.decode("utf-8"))
    except ValueError:
        return None, "raw table is not JSON"
    if not isinstance(raw, dict) or raw.get("schema") != "mg.multiverse.raw/1":
        return None, "raw table schema is not mg.multiverse.raw/1"
    return (raw, got, est, outcome, (res.get("primary") or {}).get("p_raw")), None


def analyze(ctx):
    root, out = ctx.root, ctx.out_dir
    row = ((read_json(root / VALIDATED) or {}).get("methods") or {}).get("cluster_bootstrap_ci") or {}
    min_clusters = row.get("min_clusters") if row.get("status") == "validated" else None
    coverage, controls = [], {}
    for name in ("robust", "fragile"):  # 1. planted controls first
        c = read_json(root / CONTROLS / f"{name}.json") or {}
        raw = c.get("raw") or {}
        sha = hashlib.sha256(json.dumps(raw, sort_keys=True).encode("utf-8")).hexdigest()
        summ, why = analyse(f"control-{name}", f"control.{name}", raw, sha, c.get("frozen_estimate"), min_clusters, out)
        got = summ["label"] if summ else f"not analysed: {why}"
        controls[name] = {"expected": c.get("expected_label"), "label": got,
                          "share": summ and summ["share"],
                          "most_influential_dimension": summ and summ.get("most_influential_dimension")}
        coverage.append({"unit": f"control-{name}", "status": "labelled" if summ else "not_analysed"})
    per, not_run, secondary, frozen_p = [], [], {}, {}
    for entry, key in primaries(root):  # 2-4. every registry primary
        src, why = source(root, entry)
        if src is None:
            not_run.append({"entry": entry, "key": key, "reason": why})
            coverage.append({"unit": key, "status": "not_run"})
            continue
        raw, sha, est, outcome, frozen_p[entry] = src
        summ, why = analyse(entry, key, raw, sha, est, min_clusters, out)
        if summ is None:
            not_run.append({"entry": entry, "key": key, "reason": why})
            coverage.append({"unit": key, "status": "not_run"})
            continue
        per.append({"entry": entry, "key": key, "share": summ["share"], "label": summ["label"], "n": summ.get("n"),
                    "sampled": summ.get("sampled"), "frozen_outcome": outcome, "frozen_estimate": est})
        secondary[entry] = summ
        coverage.append({"unit": key, "status": "labelled"})
    beside = {"schema": "mg.r6.e39.frozen_beside/1", "note": "read-only copy; E39 never changes these values",
              "family_table": FAMILY_TABLE, "rows": []}
    ft = read_json(root / FAMILY_TABLE)
    if isinstance(ft, dict):
        beside["family_table_sha256"] = hashlib.sha256((root / FAMILY_TABLE).read_bytes()).hexdigest()
        members = {m["id"]: m for f in ft.get("families", []) for m in f.get("members", [])}
        beside["rows"] = [{"entry": r["entry"], "frozen_outcome": r["frozen_outcome"],
                           "frozen_estimate": r["frozen_estimate"], "frozen_p_raw": frozen_p.get(r["entry"]),
                           "holm_adjusted_p": (members.get(r["entry"]) or {}).get("adjusted_p")} for r in per]
    else:
        beside["rows"] = [{"entry": r["entry"], "frozen_outcome": r["frozen_outcome"],
                           "frozen_estimate": r["frozen_estimate"], "frozen_p_raw": frozen_p.get(r["entry"]),
                           "holm_adjusted_p": None} for r in per]
        beside["missing"] = "family-table.json not written yet (R6-090 runs after the primaries)"
    out.mkdir(parents=True, exist_ok=True)
    (out / "frozen-beside.json").write_bytes((json.dumps(beside, indent=1, sort_keys=True) + "\n").encode("utf-8"))
    not_covered = [dict(r, m2="mixed") for r in not_run if r["reason"].startswith("not representable: ")]
    common = {"coverage": coverage, "controls": controls, "not_run": not_run, "family": None, "moves": [],
              "not_covered": not_covered, "zeros_note": ZEROS_NOTE}
    wrong = [n for n, c in controls.items() if c["label"] != c["expected"]]
    if wrong:
        return dict(common, outcome="not_estimable",
                    reason="void: control mislabelled (" + ", ".join(f"{n} labelled {controls[n]['label']}, expected "
                                                                  f"{controls[n]['expected']}" for n in wrong) + ")")
    labelled = [r for r in per if r["share"] is not None]
    if not labelled:
        return dict(common, outcome="not_estimable", reason=f"no primary could be analysed ({len(not_run)} not_run, "
                    f"{len(per) - len(labelled)} without a sign); the not_run list names each reason")
    shares = sorted(r["share"] for r in labelled)
    return dict(common, outcome="support",
                primary={"metric": "same-sign share per primary (robust >= 0.9, fragile < 0.5)",
                         "estimate": stats.median(shares), "estimate_is": "median same-sign share over the labelled "
                         "primaries (deviation D5)", "mde": "not_applicable (descriptive census)", "per": per},
                secondary=secondary)
