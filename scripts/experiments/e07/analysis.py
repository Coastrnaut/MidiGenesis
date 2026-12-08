"""E07 X5b MIDI export roundtrip (MG-774, R6-028): the step list, run by run_experiment.py.

Round 7 MG-939 moved the analysis to C++ (tools/evidence/entries/e07.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the studio catalog (`--help`);
2. per census unit (engine fixtures, the 24 R6-004 songs, seed 20261203) the old `export --format package` and the
   re-import `snapshot --input A.mid --out B.mid`, then one `studio smf diff --what notes [--drop-report]` (MG-917, the
   old compare and drop-report coverage);
3. the accepted recorded plans, chosen by the R6-220 loader (corpus.py; research K5: no C++ selection command on main),
   X8 overlap plans first, the same way.
Then `mg_evidence entry analyze --entry E07` writes units.json, roundtrip-paths.json and the result.
Constants and deviations: `mg_evidence entry describe --entry E07`.
"""
import json
import shutil
import tempfile
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E07"  # the runner reads deviations from `entry describe`


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def call(ctx, args):
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ctx.calls


def roundtrip(ctx, tmp, u):
    """Export a package, re-import its SMF, diff the two files: the unit with its call numbers."""
    folder = tmp / f"{len(list(tmp.iterdir())):04d}"
    pkg = folder / "pkg"
    pkg.mkdir(parents=True)
    a_path, report, b_path = pkg / "song" / "full_composition.mid", pkg / "song" / "export_report.json", folder / "reimport.mid"
    calls = {"export": None, "reimport": None, "diff": None}
    code, _, calls["export"] = call(ctx, ["export", "--input", str(u.pop("file")), "--seed", str(u["seed"]),
                                          "--format", "package", "--out", str(pkg)])
    if code == 0 and a_path.is_file():
        code, _, calls["reimport"] = call(ctx, ["snapshot", "--input", str(a_path), "--out", str(b_path), "--overwrite"])
        if code == 0 and b_path.is_file():
            report_arg = ["--drop-report", str(report)] if report.is_file() else []
            calls["diff"] = call(ctx, ["smf", "diff", "--a", str(a_path), "--b", str(b_path), "--what", "notes",
                                       *report_arg])[2]
    return dict(u, calls=calls, a_file=a_path.is_file(), b_file=b_path.is_file())


def recorded_units(ctx, k):
    """Accepted recorded plans through the R6-220 loader, X8 plans first: (units, summary)."""
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return [], {"status": "not_estimable", "missing_sources": missing,
                    "reason": f"recorded sources absent from this checkout ({len(missing)}); no cell is synthesised"}
    cells = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    order = {tuple(x): i for i, x in enumerate(k["X8"])}
    accepted = sorted((r for r in cells if r["grade"] == "bindable"),
                      key=lambda r: (order.get((r["arm"], r["prompt"], r["seed"]), len(order)), r["id"]))
    failed, excluded = {}, []
    for r in cells:
        if r["grade"] != "bindable":
            if r["reason"] in ("mgl_sha256_mismatch", "plan_missing"):
                excluded.append({"id": r["id"], "reason": r["reason"], "plan_file": r["plan_file"]})
            else:
                failed[r["arm"]] = failed.get(r["arm"], 0) + 1
    us = [{"unit": f"{r['arm']}_{r['prompt']}_{r['seed']}", "kind": "recorded_plan", "seed": r["seed"],
           "file": ctx.root / r["plan_file"], "label": r["label"], "provider": r["provider"],
           "x8": (r["arm"], r["prompt"], r["seed"]) in order} for r in accepted]
    return us, {"status": "observed", "accepted": len(accepted), "failed_by_arm": dict(sorted(failed.items())),
                "excluded": excluded}


def analyze(ctx):
    k = constants(ctx)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "release": "release" in ctx.bin_dirs,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "catalog_call": None, "units": [], "recorded": None, "recorded_units": []}
    if steps["release"]:
        code, cat, steps["catalog_call"] = call(ctx, ["--help"])
        ids = {c["id"] for c in cat["result"]["commands"]} if code == 0 and cat is not None else set()
        if all(c in ids for c in k["COMMANDS"]):
            units = [{"unit": f.stem, "kind": "engine_fixture", "file": f, "seed": k["SEED"], "label": None}
                     for d in k["ENGINE_DIRS"] for f in sorted((ctx.root / d).glob("*.mgl"))]
            units += [{"unit": s, "kind": "r6_song", "file": ctx.root / k["SONGS"] / f"{s}.mgl", "seed": k["SEED"],
                       "label": None} for s in k["SONG_IDS"]]
            tmp = Path(tempfile.mkdtemp(prefix="e07-"))
            try:
                steps["units"] = [roundtrip(ctx, tmp, u) for u in units]
                rec, steps["recorded"] = recorded_units(ctx, k)
                steps["recorded_units"] = [roundtrip(ctx, tmp, u) for u in rec]
            finally:
                shutil.rmtree(tmp, ignore_errors=True)
        else:
            ctx.check("catalog", "missing", "midigenesis_ws lacks " + ", ".join(c for c in k["COMMANDS"] if c not in ids))
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True, default=str), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
