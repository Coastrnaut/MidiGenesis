"""E02 plan ablation suite (MG-783, R6-053): the step list, run by run_experiment.py. Round 7 MG-930 moved the analysis
to C++ (tools/evidence/entries/e02.cpp); this file makes the studio calls and lists them in steps.json: every arm of
every plan written by `studio mgl ablate` (MG-918) before anything is realised (S3 the R6-004 songs and briefs, S1/S2
the accepted MG-286 plans via corpus.py), `metrics card --all`, per arm the old calls (`reproduce`, per seed `snapshot`,
`analyze form-score` (MG-920, S3 only) and `adherence`, then `metrics`), and per S3 song its first full realisation
with two sections swapped (`lab perturb --kind swap`, RT-C17-1) read by `adherence`. `mg_evidence entry analyze --entry
E02` then reads the recorded results (MG-909) and writes the run files and the result; constants: `entry describe`.
"""
import hashlib, json, re, shutil, tempfile  # noqa: E401
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E02"  # the runner reads deviations from `entry describe`
KINDS = {"full": "full", "flat": "flat", "theme": "no-theme", "register": "no-register", "looped": "looped"}


def call(ctx, args, keep=True):  # one release studio call: (ok, its MG-909 call number, result)
    code, env = ctx.studio("release", "midigenesis_ws", args, keep=keep)
    return code == 0 and env is not None, ctx.calls, ((env or {}).get("result") or {}) if code == 0 else {}


def brief_order(side):  # section names, lowercase without trailing digits, as first-occurrence indices
    first = {}
    names = [re.sub(r"[\s\d]+$", "", s["name"]).lower() for s in ((side.get("sections") or {}).get("value") or [])]
    return [first.setdefault(x, len(first)) for x in names]


def units(ctx, k, work):
    """S3 units, then S1/S2 units from the loader; (units, loader exclusions, absent sources or None)."""
    out = []
    for song in sorted((ctx.root / k["SONGS"]).glob("main-*.mgl"))[:k["MAX_UNITS"]]:
        side_path = ctx.root / k["SIDECARS"] / f"{song.stem}.targets.json"
        side = json.loads(side_path.read_text(encoding="utf-8"))
        out.append({"stratum": "S3", "unit": song.stem, "group": song.stem, "source": song, "brief": side_path,
                    "key_text": (side.get("key") or {}).get("value"), "target": brief_order(side),
                    "seeds": ctx.seeds[:k["N_SEEDS"]]})
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        return out, [], [{"source_path": p, "present": False} for p in missing]
    attrs = {a["id"]: a for a in json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]}
    excluded = []
    for r in corpus.load(ctx.root).iter_records("cell"):
        stratum = next((s for s, arms in k["STRATA"].items() if r["arm"] in arms), None)
        if stratum is None or (r["grade"] != "bindable" and r["reason"] != "mgl_sha256_mismatch"):
            continue
        if r["reason"] == "mgl_sha256_mismatch":
            ctx.exclude(r["id"], "plan file sha256 differs from its cell")
            excluded.append({"id": r["id"], "reason": "mgl_sha256_mismatch", "plan_file": r["plan_file"]})
            continue
        brief = work / f"brief-{r['prompt']}.json"
        brief.write_text(json.dumps(corpus.brief_targets(attrs[r["prompt"]])), encoding="utf-8")
        out.append({"stratum": stratum, "unit": re.sub(r"[^\w.-]", "_", r["id"]), "group": r["prompt"],
                    "source": ctx.root / r["plan_file"], "brief": brief, "attrs": attrs[r["prompt"]], "target": None,
                    "seeds": [r["seed"]]})
    return out, excluded, None


def ablate(ctx, u):
    u["arms"] = []
    for arm, kind in KINDS.items():
        rel = f"plans/{u['stratum']}/{u['unit']}.{arm}.mgl"
        (ctx.out_dir / rel).parent.mkdir(parents=True, exist_ok=True)
        ok, n, res = call(ctx, ["mgl", "ablate", "--input", str(u["source"]), "--kind", kind, "--out",
                                str(ctx.out_dir / rel), "--overwrite"], keep=False)
        u["arms"].append({"arm": arm, "file": rel, "ablate": n, "ok": ok and res.get("status") == "ablated",
                          "compile": None, "seeds": [], "metrics": None})


def realise(ctx, u, work):
    for a in (a for a in u["arms"] if a.pop("ok")):
        plan, seeds = str(ctx.out_dir / a["file"]), u["seeds"]
        ok, a["compile"], _ = call(ctx, ["reproduce", "--mgl", plan, "--seed", str(seeds[0])])
        if not ok:
            continue
        for seed in seeds:
            mid = work / f"{u['stratum']}-{u['unit']}-{a['arm']}-{seed}.mid"
            ok, n, _ = call(ctx, ["snapshot", "--input", plan, "--seed", str(seed), "--out", str(mid), "--overwrite"])
            s = {"seed": seed, "snapshot": n, "file_ok": mid.is_file(), "form": None, "adherence": None}
            a["seeds"].append(s)
            if not (ok and s["file_ok"]):
                continue
            if u["target"] is not None:
                target = ",".join(str(t) for t in u["target"]) or "-"
                s["form"] = call(ctx, ["analyze", "form-score", "--input", str(mid), "--target", target])[1]
            s["adherence"] = call(ctx, ["adherence", "--plan", plan, "--brief", str(u["brief"]), "--score", str(mid)])[1]
            if a["arm"] == "full" and seed == seeds[0]:
                u["full_mid"] = mid
        a["metrics"] = call(ctx, ["metrics", "--mgl", plan, "--seeds", ",".join(str(s) for s in seeds)])[1]


def swap(ctx, u, work):
    u["swap"] = {"perturb": None, "adherence": None} if u["stratum"] == "S3" else None
    if u.get("full_mid") and u["swap"]:
        plan, out = str(ctx.out_dir / u["arms"][0]["file"]), work / f"swap-{u['unit']}.mid"
        ok, u["swap"]["perturb"], res = call(ctx, ["lab", "perturb", "--input", str(u["full_mid"]), "--kind", "swap",
                                                   "--plan", plan, "--out", str(out), "--overwrite"], keep=False)
        if ok and res.get("status") == "perturbed":
            u["swap"]["adherence"] = call(ctx, ["adherence", "--plan", plan, "--score", str(out)])[1]


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    work = Path(tempfile.mkdtemp(prefix="e02-"))
    try:
        us, excluded, absent = units(ctx, k, work)
        for u in us:  # every ablated file is written before any realisation
            ablate(ctx, u)
        cards = call(ctx, ["metrics", "card", "--all"])[1]
        for u in us:
            realise(ctx, u, work)
        for u in us:  # RT-C17-1 after every realisation, as the old script
            swap(ctx, u, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    keys = ("stratum", "unit", "group", "target", "seeds", "key_text", "attrs", "arms", "swap")
    return ctx.entry_analyze(EVIDENCE_ENTRY, {
        "cards_call": cards, "analysis_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "excluded": excluded, "absent": absent, "units": [{x: u[x] for x in keys if x in u} for u in us]})
