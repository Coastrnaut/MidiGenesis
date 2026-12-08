"""E64 X6b metric null control and graded perturbations on varied material (MG-818, R6-228): the step list, run by
run_experiment.py.

Round 7 MG-938 moved the analysis to C++ (tools/evidence/entries/e64.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the studio catalog and `studio metrics card --all`; `mg_evidence entry step --step perturbations` writes
   perturbations.json (kinds, strengths, expected metrics, the format-loss rule and card-named inputs) before any arm;
2. per song the old chain, stopping at the first unobserved step: analyze the plan, export it as a project and as SMF,
   export the SMF again, analyze project, SMF and SMF again;
3. the writer identity: `studio smf dump --notes` of the first SMF, `studio smf write --like` of those notes unchanged,
   analyzed; `entry step --step writer` says whether it moved a metric;
4. only then the nine cells: `studio lab perturb` (MG-919, the old perturbations with random.Random(seed + song
   number)) and an analysis of each written file.
Then `mg_evidence entry analyze --entry E64` writes cells.json and the result. Constants: `entry describe --entry E64`.
"""
import json

EVIDENCE_ENTRY = "E64"


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def call(ctx, args, keep=True):
    """(observed: exit 0 with an envelope, envelope, MG-909 call number) of one studio call."""
    code, env = ctx.studio("release", "midigenesis_ws", args, keep=keep)
    return code == 0 and env is not None, env, ctx.calls


def step(ctx, name, *calls):
    args = ["entry", "step", "--entry", EVIDENCE_ENTRY, "--step", name, "--run", str(ctx.out_dir), "--run-id", ctx.run_id]
    code, env = ctx.evidence(args + [x for n in calls for x in ("--call", str(n))])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry step {name}: exit {code} {env}")
    return env["result"]


def song_steps(ctx, k, number, song):
    src, work = ctx.root / k["SONG_DIR"] / f"{song}.mgl", ctx.out_dir / "songs-e64" / song
    c, files = {}, {}

    def export(name, source, fmt):
        (work / name).mkdir(parents=True, exist_ok=True)
        ok, env, c["export_" + name] = call(ctx, ["export", "--input", str(source), "--format", fmt,
                                                  "--out", str(work / name)])
        if ok:
            files[name] = work / name / env["result"]["files"][0]["name"]
            ctx.keep_song(files[name], "null", f"{song}-{name}", k["SEED"])
        return ok

    def analyze(key, path, need_metrics=True):
        ok, env, c[key] = call(ctx, ["analyze", "--all", "--input", str(path)])
        return ok and (bool(env["result"]["report"]["metrics"]) or not need_metrics)

    chain = (lambda: analyze("analyze_plan", src), lambda: export("project", src, "mgproj"),
             lambda: export("smf1", src, "mid"), lambda: export("smf2", files["smf1"], "mid"),
             lambda: analyze("analyze_project", files["project"]), lambda: analyze("analyze_smf1", files["smf1"]),
             lambda: analyze("analyze_smf2", files["smf2"], need_metrics=False))
    if not all(link() for link in chain):  # stops at the first unobserved step, as the old chain
        return {"song": song, "calls": c, "cells": []}
    notes, ident = work / "identity-notes.json", work / "writer-identity.mid"
    ok, env, c["dump"] = call(ctx, ["smf", "dump", "--input", str(files["smf1"]), "--notes"])
    notes.write_text(json.dumps({"notes": env["result"]["notes"]}), encoding="utf-8")
    c["write_identity"] = call(ctx, ["smf", "write", "--from", str(notes), "--like", str(files["smf1"]),
                                     "--out", str(ident)], keep=False)[2]
    ctx.keep_song(ident, "identity", song, k["SEED"])
    c["analyze_identity"] = call(ctx, ["analyze", "--all", "--input", str(ident)])[2]
    cells = []
    if step(ctx, "writer", c["analyze_smf1"], c["analyze_identity"])["writer"] == "observed":
        for kind in [x for x in k["KIND_ORDER"] if x in k["KINDS"]]:
            for level in (1, 2, 3):
                out = work / f"{kind}-{level}.mid"
                ok, env, n = call(ctx, ["lab", "perturb", "--input", str(files["smf1"]), "--kind", k["PERTURB_KIND"][kind],
                                        "--strength", str(level), "--seed", str(k["SEED"] + number), "--out", str(out)],
                                  keep=False)
                cell = {"kind": kind, "level": level, "perturb": n, "analyze": None}
                if ok and env["result"]["status"] == "perturbed":
                    ctx.keep_song(out, kind, f"{song}-l{level}", k["SEED"] + number)
                    cell["analyze"] = call(ctx, ["analyze", "--all", "--input", str(out)])[2]
                cells.append(cell)
    return {"song": song, "calls": c, "cells": cells}


def analyze(ctx):
    k = constants(ctx)
    ok, env, catalog = call(ctx, ["--help"])
    found = ok and {"analyze", "export"} <= {c["id"] for c in env["result"]["commands"]}
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "catalog_call": catalog,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "cards_call": None, "songs": []}
    if found:
        steps["cards_call"] = call(ctx, ["metrics", "card", "--all"])[2]
        step(ctx, "perturbations", steps["cards_call"])  # perturbations.json before any arm runs
        steps["songs"] = [song_steps(ctx, k, number, song) for number, song in enumerate(k["SONGS"], 1)]
    else:
        ctx.check("analyze_export", "missing", "no studio analyze or export in this build (R6-069)")
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
