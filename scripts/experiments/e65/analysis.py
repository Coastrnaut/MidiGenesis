"""E65 X2c adherence over the non-default genre presets (MG-819, R6-229): the step list, run by run_experiment.py.

Round 7 MG-949 moved the analysis to C++ (tools/evidence/entries/e65.cpp). This file writes the re-targeted briefs and
makes the studio calls of the registered analysis, in the old order, listing them in steps.json:
1. the catalog (`--help`): without `song create` (MG-696) no further call;
2. the probe: the first brief with no genre, realised offline with `studio song create --until generate` (one seed of
   the 20261203 family) and scored with `studio adherence` (R6-007); `mg_evidence entry step --step presets` then
   names the build's default and non-default presets from that realisation's genre block;
3. every R6-004 brief re-targeted to the default and then each non-default preset (the sidecar's `hints.genre`
   replaced, all other targets kept), realised and scored the same way. A realisation without a genre block, or that
   timed out, crashed or exited non-zero, is not scored.
Then `mg_evidence entry analyze --entry E65` reads the recorded replies, writes per-preset.json and returns the result.

A check on a frozen set. Primary: realisations that used another preset without announcing it (silent fallbacks,
invariant 0). Secondaries: pass rate per preset, announced fallbacks per preset, presets below the default preset's
pass rate. Counts and proportions only: no test, no interval, no p. Outcome (spec FR-004), decided by the C++
analysis: not_estimable when a cell is not observed (no realisation command, no genre block, an excluded technical
failure), with a coverage table; contrary on any silent fallback; support otherwise. E65 has no null rule.
Constants: `mg_evidence entry describe --entry E65` (BRIEFS, SEED and PRESET_LIMIT overridable in test mode only).
"""
import json

EVIDENCE_ENTRY = "E65"  # the runner reads deviations from `entry describe`


def write_brief(ctx, k, brief, preset):
    """The brief's sidecar with hints.genre = preset (no genre for the probe) in the output folder; returns its path."""
    data = json.loads((ctx.root / k["SIDECARS"] / f"{brief}.targets.json").read_text(encoding="utf-8"))
    hints = data.setdefault("hints", {})
    if preset:
        hints["genre"] = preset
    else:
        hints.pop("genre", None)
    p = ctx.out_dir / "briefs" / f"{brief}-{preset or 'none'}.json"
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(json.dumps(data, indent=1), encoding="utf-8")
    return p


def cell_calls(ctx, k, brief, preset):
    """One cell's calls: song create, then adherence when the realisation exited 0 with a genre block."""
    f = write_brief(ctx, k, brief, preset)
    cell = ctx.out_dir / "cells" / f"{brief}-{preset or 'none'}"
    cell.parent.mkdir(parents=True, exist_ok=True)
    code, env = ctx.studio("release", "midigenesis_ws", [
        "song", "create", "--brief", str(f), "--until", "generate", "--input", str(ctx.root / k["SONGS"] / f"{brief}.mgl"),
        "--seed", str(k["SEED"]), "--out", f"{cell}.mid", "--plan-out", f"{cell}.mgl"])
    row = {"preset": preset, "brief": brief, "create_call": ctx.calls, "adherence_call": None}
    genre = ((env or {}).get("result") or {}).get("genre") if env is not None else None
    if code == 0 and isinstance(genre, dict) and "used" in genre:
        ctx.studio("release", "midigenesis_ws",
                   ["adherence", "--plan", f"{cell}.mgl", "--brief", str(f), "--score", f"{cell}.mid"])
        row["adherence_call"] = ctx.calls
    return row


def analyze(ctx):
    """The catalog, the probe, then every (preset, brief) cell in the old order (row O10)."""
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    steps = {"help_call": ctx.calls, "probe": None, "cells": []}
    commands = ((catalog or {}).get("result") or {}).get("commands", [])
    if not any(c.get("id") == "song create" for c in commands):
        ctx.check("song_create", "missing", "no studio song create in this build (MG-696)")
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    steps["probe"] = cell_calls(ctx, k, k["BRIEFS"][0], "")
    plan = ctx.entry_step(EVIDENCE_ENTRY, "presets", steps)
    if not plan["ok"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    for preset in [plan["default"]] + plan["presets"]:
        for brief in k["BRIEFS"]:
            steps["cells"].append(cell_calls(ctx, k, brief, preset))
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
