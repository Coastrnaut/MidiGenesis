"""E29 autonomous loop vs one-shot best-of-N at matched compute (MG-787, R6-097): the step list, run by run_experiment.py.
Round 7 MG-933 moved the analysis to C++ (tools/evidence/entries/e29.cpp). This file makes the old calls in the old order
(per brief x seed a fresh workspace per run; L, R, G, S via `studio auto run`, `auto log`, the listening export and `auto
curve`; O as 12 singles stopping at the first failure; L24; the rerun census; the recorded-plan stratum via corpus.py)
and lists them in steps.json for `mg_evidence entry analyze --entry E29` (MG-909 recorded results; `entry describe`)."""
import json, shutil, tempfile  # noqa: E401
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E29"  # the runner reads deviations from `entry describe`


def run_arm(ctx, k, ws, plan, brief, arm, seed, budget, stop, key):
    args = ["auto", "run", "--project", str(ws), "--provider", "offline", "--plan", str(plan), "--brief", str(brief),
            "--budget", json.dumps({"evaluations": budget}), "--arm", k["ARM_FLAG"][arm], "--seed", str(seed)]
    stop = {k: stop[k] for k in ("patience", "margin", "max_iterations")} if arm != "S" else None  # the old key order
    code, env = ctx.studio("release", "midigenesis_ws", args + (["--stop", json.dumps(stop)] if arm != "S" else []))
    rec = {"run": ctx.calls, "log": None, "evals": False, "error": None}
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(key, "timeout" if code is None else f"crash exit {code}")
    elif code != 0:
        rec["error"] = ((env or {}).get("error") or {}).get("code")  # refused: the old status names the code
    if code != 0:
        return rec
    n = str(env["result"]["run"])
    code, log = ctx.studio("release", "midigenesis_ws", ["auto", "log", "--project", str(ws), "--run", n])
    rec["log"] = ctx.calls
    if code != 0 or not log:
        ctx.exclude(key + "|log", f"auto log exit {code}")
        return rec
    steps = [r.get("step") or {} for r in (log.get("result") or {}).get("records") or []]
    rec["evals"] = any(s.get("kind") == "check" and s.get("evaluation") for s in steps)
    keep_song(ctx, k, ws, env["result"].get("branch"), arm, key, seed)
    ctx.studio("release", "midigenesis_ws", ["auto", "curve", "--project", str(ws), "--run", n])
    return rec


def keep_song(ctx, k, ws, branch, arm, key, seed):
    if not branch:
        return
    out = Path(str(ws) + "-export")
    out.mkdir(parents=True, exist_ok=True)
    code, _ = ctx.studio("release", "midigenesis_ws", ["export", "--project", str(ws), "--branch", str(branch), "--format",
                                                       "mid", "--out", str(out), "--overwrite"])
    mids = sorted(out.glob("*.mid")) if code == 0 and out.is_dir() else []
    if not mids:
        return ctx.exclude(key + "|song", f"export exit {code}")
    parts = key.split("|")  # brief|seed|arm|tag, or a recorded-plan id
    unit, tag = (parts[0], parts[3]) if len(parts) == 4 else (key, "recorded")
    ctx.keep_song(mids[0], arm if tag == "main" else f"{arm}-{tag}", unit, seed,
                  command=f"studio auto run --arm {k['ARM_FLAG'][arm]}; studio export --branch {branch}")


def ok(rec):
    return rec.get("import", 0) == 0 and rec["log"] is not None and rec["evals"]


def recorded(ctx, k, tmp):
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        return {"absent_reason": f"recorded sources absent from this checkout ({len(missing)}); no cell is synthesised"}
    attrs = {a["id"]: a for a in json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]}
    rows, excluded = [], []
    for r in (r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS):
        row = {"provider": r["provider"], "label": r["label"], "status": "not_accepted"}
        if r["reason"] == "mgl_sha256_mismatch":
            ctx.exclude(r["id"], "plan file sha256 differs from its cell")
            excluded.append(r["id"])
            row["status"] = "excluded"
        elif r["grade"] == "bindable":
            brief, ws, plan = tmp / f"rec-{r['id']}.json", tmp / f"rec-ws-{len(rows)}", ctx.root / r["plan_file"]
            brief.write_text(json.dumps(corpus.brief_targets(attrs[r["prompt"]])), encoding="utf-8")
            row.update(status="bindable", **{"import": ctx.workspace_import("release", plan, ws, int(r["seed"]))[0]})
            if row["import"] == 0:
                row["L"] = run_arm(ctx, k, ws, plan, brief, "L", int(r["seed"]), k["BUDGET"], k["STOP_D"], r["id"])
                row["singles"] = [run_arm(ctx, k, ws, plan, brief, "S", int(r["seed"]) + i, 1, None, r["id"])
                                  for i in range(k["N_O"])]
        rows.append(row)
    return {"absent_reason": None, "rows": rows, "excluded": excluded}


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    if "release" not in ctx.bin_dirs:
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"early": {"kind": "no_binaries"}})
    tmp, cells = Path(tempfile.mkdtemp(prefix="e29-")), []

    def run_cell(c, arm, budget, stop, tag, seed=None):
        seed = c["seed"] if seed is None else seed
        ws = tmp / f"ws-{c['brief']}-{seed}-{arm}-{tag}"
        code, _ = ctx.workspace_import("release", c["plan"], ws, seed)
        if code != 0:
            return {"import": code if code is not None else "timeout", "run": None, "log": None, "evals": False}
        return dict(run_arm(ctx, k, ws, c["plan"], c["brief_file"], arm, seed, budget, stop,
                            f"{c['brief']}|{seed}|{arm}|{tag}"), **{"import": 0})
    try:
        for b in k["SONG_IDS"]:
            for s in ctx.seeds:
                c = {"brief": b, "seed": int(s), "plan": ctx.root / k["SONGS"] / f"{b}.mgl",
                     "brief_file": ctx.root / k["SIDECARS"] / f"{b}.targets.json", "arms": {}}
                for arm in k["ARMS"]:
                    c["arms"][arm] = run_cell(c, arm, 1 if arm == "S" else k["BUDGET"], k["STOP_D"], "main")
                if c["arms"]["L"].get("error") == "studio.usage.unknown_command":
                    return ctx.entry_analyze(EVIDENCE_ENTRY, {"early": {
                        "kind": "no_command", "brief": b, "seed": s, "status": "refused: studio.usage.unknown_command"}})
                c["arms"]["O"] = []  # realisation i at seed s + i; the first is S; stops at the first failure
                for i in range(1, k["N_O"]):
                    if not ok(c["arms"]["S"] if i == 1 else c["arms"]["O"][-1]):
                        break
                    c["arms"]["O"].append(run_cell(c, "S", 1, None, f"o{i}", int(s) + i))
                c["arms"]["L24"] = run_cell(c, "L", k["TRACE_BUDGET"], k["STOP_TRACE"], "trace")
                cells.append(c)
        census = [run_cell(c, "L", k["TRACE_BUDGET"], k["STOP_D"], "rerun") for c in
                  (cells[::k["RERUN_EVERY"]] or cells[:1])]
        rec = recorded(ctx, k, tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return ctx.entry_analyze(EVIDENCE_ENTRY, {"cells": [{x: c[x] for x in ("brief", "seed", "arms")} for c in cells],
                                              "census": census, "recorded": rec})
