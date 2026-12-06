"""E42 brief-paraphrase robustness of the offline parser (MG-799, R6-144): registered analysis, run by run_experiment.py.

A check against a threshold frozen before the run (0.90; no p, no claim family). Each of the 24 R6-004 briefs and its
10 frozen meaning-preserving paraphrases (MG-713 set, checked against its manifest) goes through the offline prose
parser on the MG-716 plan path (`studio song create --until generate --plan-out`, a prose-only brief); the plan's
fields are read and compared with the MG-716 helpers of validity.py. Primary: explicit-field agreement (tempo, metre,
key, length and section count all equal to the original's) with a brief-cluster percentile bootstrap 95% interval.
Secondaries: per-field (genre included) and per-class agreement, silent defaults, parse failures; the mock provider
runs once on main-01 as a labelled pipeline check, never analysed.

Outcome (spec FR-006): support when the lower bound is >= 0.90 and each explicit field >= 0.90; contrary when the upper
bound is < 0.90 or an explicit field < 0.90; null otherwise; not_estimable on a changed set, a failed probe or no pair.
"""
import hashlib
import json

import stats
import validity

THRESHOLD = 0.90
RESAMPLES = 10000
BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]
SEED = "20261203"
SONG = "tests/fixtures/r6/main/songs/main-01.mgl"
SET_DIR = "tests/r6/metamorphic/briefs"
EXPLICIT = ("tempo", "metre", "key", "length_bars", "section_count")
FIELDS = EXPLICIT + ("genre", "section_names")
DEVIATIONS = [
    "E42 method note: the entry names `studio song create --until plan`; that stage prints no field values, so the "
    "MG-716 harness path is used (`--until generate --plan-out`, fields read from the generation plan).",
    "E42 method note: the entry says the paraphrase manifest hash is in the entry; its text carries none. The pin is the "
    "MG-713 manifest tests/r6/metamorphic/briefs/manifest.json (every file's sha256 checked before any call).",
    "E42 method note: the set tags paraphrases with three Bhagat and Hovy classes (synonym substitution, filler "
    "insertion, change of voice) onto which MG-713's README maps the entry's six class names; per-class agreement is "
    "reported for the tags present.",
]


def set_problems(root):
    files = json.loads((root / SET_DIR / "manifest.json").read_text(encoding="utf-8")).get("files") or {}
    bad = [name for name, want in sorted(files.items())
           if hashlib.sha256(validity.read_lf(root / SET_DIR / name)).hexdigest() != want]
    return bad or [b for b in BRIEFS if f"{b}.json" not in files]


def plan(ctx, name, text, extra=()):
    """One prose-only brief to its generation plan: (status, fields or None, announced fields)."""
    cell = ctx.out_dir / "cells" / name
    cell.mkdir(parents=True, exist_ok=True)
    (cell / "brief.json").write_text(json.dumps({"schema": "mg.composer.brief/1", "prompt": text}), encoding="utf-8")
    code, env = ctx.studio("release", "midigenesis_ws", [
        "song", "create", "--brief", str(cell / "brief.json"), "--until", "generate", "--seed", SEED,
        "--plan-out", str(cell / "plan.mgl"), "--overwrite", *extra])
    if code is None or env is None:
        ctx.exclude(name, "timeout" if code is None else f"crash exit {code}")
        return "excluded", None, (), {}
    res = env.get("result") or {}
    if code != 0 or not (cell / "plan.mgl").is_file():
        return "parse_failure", None, (), res
    genre = res.get("genre") or {}
    fields = validity.plan_fields((cell / "plan.mgl").read_text(encoding="utf-8"), genre.get("used"))
    return "observed", fields, (("genre",) if genre.get("fallback_announced") else ()), res


def rate(clusters):
    cl = [c for c in clusters if c]
    if not cl:
        return {"rate": None, "interval": None, "pairs": 0, "briefs": 0}
    r = stats.cluster_bootstrap_ci(cl, stats.mean, RESAMPLES, int(SEED))
    return {"rate": round(r["estimate"], 6), "interval": [round(v, 6) for v in r["interval"]],
            "pairs": r["n_units"], "briefs": r["n_clusters"]}


def mock_check(ctx, doc, song):
    """Pipeline check only: authored replies equal to the offline plan of the same text; never analysed."""
    project = ctx.out_dir / "mock-project"
    code, _ = ctx.workspace_import("release", song, project, int(SEED))
    rows = []
    if code != 0:
        return {"status": f"setup import exit {code}", "rows": rows}
    for args in (["consent", "record", "--project", str(project), "--scope", "mock", "--i-agree"],
                 ["budget", "set", "--project", str(project), "--session", "studio", "--max-requests", "6"]):
        code, _ = ctx.studio("release", "midigenesis_ws", args)
        if code != 0:
            return {"status": f"setup {args[0]} exit {code}", "rows": rows}
    for pid, text in ((doc["brief_id"] + "-orig", doc["original"]), (doc["paraphrases"][0]["id"], doc["paraphrases"][0]["text"])):
        st, _, _, _ = plan(ctx, f"mock-replies/{pid}", text, ("--input", str(song)))
        reply = ctx.out_dir / "cells" / "mock-replies" / pid / "plan.mgl"
        if st != "observed":
            rows.append({"id": pid, "arm": "mock", "label": "mock", "is_model_result": False, "status": "no_reply"})
            continue
        script = {"format": "mg.mock_script", "version": 1, "name": "e42-" + pid, "replies": {
            "format": "mg.authored_replies", "version": 1,
            "replies": [{"text": json.dumps({"mgl": reply.read_text(encoding="utf-8")})}]}}
        path = ctx.out_dir / "mock-scripts" / f"{pid}.mock.json"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(script, sort_keys=True), encoding="utf-8")
        st, _, _, res = plan(ctx, f"mock/{pid}", text, ("--project", str(project), "--provider", "mock:" + str(path)))
        rows.append({"id": pid, "arm": "mock", "label": "mock", "is_model_result": False, "status": st,
                     "provider_is_mock": (res.get("provider") or {}).get("is_mock") is True})
    return {"status": "ran", "rows": rows}


def analyze(ctx):
    bad = set_problems(ctx.root)
    if bad:
        return {"outcome": "not_estimable", "reason": "paraphrase set differs from its frozen manifest: " + ", ".join(bad),
                "coverage": [{"file": b, "status": "sha256 differs or missing"} for b in bad]}
    song = ctx.root / SONG
    st, probe, _, _ = plan(ctx, "probe", validity.ROBUST_PROBE_TEXT, ("--input", str(song)))
    if st != "observed":
        return {"outcome": "not_estimable", "reason": f"the neutral probe failed ({st})",
                "coverage": [{"unit": "probe", "status": st}]}
    defaults = {f: probe[f] for f in validity.ROBUST_FIELDS}
    docs = [json.loads(validity.read_lf(ctx.root / SET_DIR / f"{b}.json").decode("utf-8")) for b in BRIEFS]
    pairs, coverage = [], []
    for d in docs:
        ost, orig, _, _ = plan(ctx, f"offline/{d['brief_id']}-orig", d["original"], ("--input", str(song)))
        for p in d["paraphrases"]:
            row = {"id": p["id"], "brief": d["brief_id"], "arm": "offline", "label": "offline", "is_model_result": False,
                   "classes": sorted({t["class"] for t in p["templates"]}),
                   "templates": sorted(t["id"] for t in p["templates"]), "parse_failure": None, "fields": None}
            if ost == "excluded":
                row["status"] = "excluded: original"
            else:
                pst, para, announced, _ = plan(ctx, f"offline/{p['id']}", p["text"], ("--input", str(song)))
                row["status"] = pst if pst == "excluded" else "observed"
                if pst == "parse_failure" or ost == "parse_failure":
                    row["parse_failure"] = "paraphrase" if pst == "parse_failure" else "original"
                elif pst == "observed":
                    row["fields"] = validity.compare(orig, para, p["targets"], p["text"], defaults, announced)
            if row["status"] == "observed":
                f = row["fields"]
                row["agree"] = bool(f) and all(f[k]["verdict"] == "same" for k in EXPLICIT)
            coverage.append({"pair": p["id"], "status": row["status"]})
            pairs.append(row)
    seen = [r for r in pairs if r["status"] == "observed"]
    if not seen:
        return {"outcome": "not_estimable", "reason": "no pair observed", "coverage": coverage}

    def clusters(value, keep=lambda r: True):
        return [[value(r) for r in seen if r["brief"] == b and keep(r)] for b in BRIEFS]

    def same(field):
        return lambda r: float(bool(r["fields"]) and r["fields"][field]["verdict"] == "same")

    primary_r = rate(clusters(lambda r: float(r["agree"])))
    fields = {f: rate(clusters(same(f))) for f in FIELDS}
    classes = {c: rate(clusters(lambda r: float(r["agree"]), lambda r, c=c: c in r["classes"]))
               for c in sorted({c for r in seen for c in r["classes"]})}
    silent = {f: rate(clusters(lambda r, f=f: float(r["fields"][f]["target_check"] == "silent_default"),
                               lambda r, f=f: bool(r["fields"]) and r["fields"][f]["stated"])) for f in FIELDS}
    failures = rate(clusters(lambda r: float(r["parse_failure"] is not None)))
    mock = mock_check(ctx, docs[0], song)
    agreement = {"primary": primary_r, "fields": fields, "classes": classes, "silent_defaults": silent,
                 "parse_failures": failures, "threshold": THRESHOLD}
    (ctx.out_dir / "pairs.json").write_text(json.dumps({"pairs": pairs, "mock": mock["rows"]}, indent=1, sort_keys=True),
                                            encoding="utf-8")
    (ctx.out_dir / "agreement.json").write_text(json.dumps(agreement, indent=1, sort_keys=True), encoding="utf-8")
    lo, hi = primary_r["interval"]
    low_fields = [f for f in EXPLICIT if fields[f]["rate"] is not None and fields[f]["rate"] < THRESHOLD]
    if hi < THRESHOLD or low_fields:
        weak = sorted(classes, key=lambda c: classes[c]["rate"])[:1]
        outcome = "contrary"
        reason = (f"explicit-field agreement {primary_r['rate']} [{lo}, {hi}] against {THRESHOLD}; fields below "
                  f"{THRESHOLD}: {', '.join(low_fields) or 'none'}; weakest class: {', '.join(weak)}")
    elif lo >= THRESHOLD:
        outcome, reason = "support", None
    else:
        outcome = "null"
        reason = f"agreement {primary_r['rate']} [{lo}, {hi}] not distinguishable from {THRESHOLD}"
    excluded = [c for c in coverage if c["status"] != "observed"]
    res = {"outcome": outcome,
           "primary": {"metric": "explicit-field agreement (tempo, metre, key, length, section count equal to the "
                                 "original's)", "estimate": primary_r["rate"], "interval": primary_r["interval"],
                       "lower_bound": lo, "threshold": THRESHOLD,
                       "fields": {f: fields[f]["rate"] for f in EXPLICIT}, "n_units": primary_r["pairs"],
                       "n_clusters": primary_r["briefs"],
                       "mde": "not_applicable: check against a frozen threshold (precision only, no p)"},
           "secondary": {"agreement": {"fields": fields, "classes": classes}, "silent_defaults": silent,
                         "parse_failures": failures, "excluded": excluded,
                         "mock": {"status": mock["status"], "rows": len(mock["rows"]),
                                  "labelled": sum(1 for r in mock["rows"] if r["label"] == "mock"),
                                  "note": "pipeline check only, never analysed or a model result"},
                         "paraphrase_set": SET_DIR + "/manifest.json"},
           "coverage": coverage}
    if reason:
        res["reason"] = reason
    return res
