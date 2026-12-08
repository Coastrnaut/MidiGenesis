"""E15 canary egress test (MG-779, R6-048): the step list, run by run_experiment.py.

Every unit carries its own canary and runs through `midigenesis_ws studio` with the runner's endpoint poller on
(`ctx.studio(..., poll=True)`: the process's TCP and UDP endpoints, loopback included, sampled every 100 ms out of
process). Round 7 MG-948 moved the analysis to C++ (tools/evidence/entries/e15.cpp). This file only makes the studio
calls of the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`); `entry step --step plan` splits it into arms (each catalogued command on canary copies of
   the 24 R6-004 songs, the offline flow `studio song create` and the mock flow on the 24 canary briefs) and answers
   each unit's canary files, output folder and arguments;
2. per unit the canary file is written and the call made with the poller on; the runner's poll record goes into
   steps.json beside the call number.
Then `mg_evidence entry analyze --entry E15` reads the recorded replies (MG-909), the poll records and the unit output
folders and returns the result (endpoints, canary egress, census, outcome). Mocks only; never a model result.
Constants: `mg_evidence entry describe --entry E15`.
"""
import json
from pathlib import Path

EVIDENCE_ENTRY = "E15"


def write(spec):
    """A canary file of the plan ({path, text}), written as the old analysis wrote it."""
    if spec:
        p = Path(spec["path"])
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(spec["text"], encoding="utf-8")


def run_unit(ctx, steps, unit):
    """One unit: its files, then the polled call; the runner's poll record is kept for the analysis."""
    Path(unit["outdir"]).mkdir(parents=True, exist_ok=True)
    write(unit["song"])
    if unit["brief"]:  # the brief JSON keeps the old key order (text, notes)
        p = Path(unit["brief"]["path"])
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(json.dumps({"text": unit["brief"]["text"], "notes": unit["notes"]}, indent=1), encoding="utf-8")
    write(unit["schedule"])
    ctx.studio("release", "midigenesis_ws", unit["args"], poll=True)
    steps["units"].append({"unit": unit["unit"], "call": ctx.calls, "poll": ctx.last_poll})


def analyze(ctx):
    release = ctx.bin_dirs.get("release")
    steps = {"root": str(ctx.root), "out_dir": str(ctx.out_dir), "bin_dir": str(release) if release else None,
             "no_binaries": not release, "help_call": None, "units": []}
    if steps["no_binaries"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    ctx.studio("release", "midigenesis_ws", ["--help"])
    steps["help_call"] = ctx.calls
    plan = ctx.entry_step(EVIDENCE_ENTRY, "plan", steps)
    ctx.log(plan["log"])
    for unit in plan["units"]:
        run_unit(ctx, steps, unit)
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
