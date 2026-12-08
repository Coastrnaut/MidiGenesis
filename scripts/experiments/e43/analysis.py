"""E43 known-groups and graded sensitivity of metrics to their constructs (MG-800, R6-148): the step list, run by
run_experiment.py.

Round 7 MG-935 moved the analysis to C++ (tools/evidence/entries/e43.cpp, on the MG-929 level summary module). This
file only makes the studio calls of the registered analysis, in the old order, and lists them in steps.json:
1. the holdout songs (stratum H): a folder given by the caller (tests pass a synthetic stand-in), or the repository
   holdout when `corpus.py holdout verify` reports `verified` (its unseal exclusions left out); otherwise no call;
2. per song (H, then the 24 main-set songs, stratum M) and seed one `studio validity levels --input SONG --seed S`
   call; a crash, timeout or refusal ends that song (excluded and listed, as before).
Then `mg_evidence entry analyze --entry E43` reads the recorded results (MG-909) and writes songs.json, metrics.json,
levels-manifest-h.json (and raw.json in a registered run) and the result. Constants and deviations: `mg_evidence entry
describe --entry E43`.
"""
import json
import os
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E43"  # the runner reads deviations from `entry describe`


def evidence(ctx, command, *args):
    """`mg_evidence entry COMMAND --entry E43 ARGS`: its result (a failure stops the analysis: not_run)."""
    code, env = ctx.evidence(["entry", command, "--entry", EVIDENCE_ENTRY, *args])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry {command} --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]


def holdout_songs(ctx, holdout):
    """(songs, problem): the given folder, or the verified repository holdout; problem names why it cannot be used."""
    if holdout is not None:
        return sorted(Path(holdout).glob("*.mgl")), None
    try:
        doc = corpus.holdout_verify(ctx.root)
    except corpus.HoldoutExit as e:
        return [], f"holdout not verified: {e}"
    if doc.get("outcome") != "verified":
        return [], f"holdout not verified: {doc.get('outcome')}"
    record = json.loads((ctx.root / corpus.UNSEAL_RECORD).read_text(encoding="utf-8"))
    skip = {x.get("file") for x in record.get("excluded") or []}
    folder = ctx.root / corpus.HOLDOUT_DIR
    return [p for p in sorted((folder / "songs").glob("*.mgl")) if f"songs/{p.name}" not in skip], None


def stratum(ctx, k, name, songs):
    """One recorded `validity levels` call per song and seed until the song's first failed seed."""
    out = []
    for song in songs[:k["MAX_SONGS"]] if k["MAX_SONGS"] else songs:
        calls = []
        for seed in k["SEEDS"]:
            args = ["validity", "levels", "--input", str(song), "--seed", str(seed)]
            if k["CONSTRUCTS"]:
                args += ["--construct", ",".join(k["CONSTRUCTS"])]
            code, env = ctx.studio("release", "midigenesis_ws", args)
            status = "excluded" if code is None or code == 1 or (code != 0 and env is None) else \
                "refused" if code != 0 else "ok"
            calls.append({"seed": seed, "call": ctx.calls, "status": status})
            if status != "ok":
                ctx.exclude(f"{name}:{song.stem}:{seed}", "crash or timeout" if status == "excluded" else "refused")
                break
        out.append({"song": song.stem, "calls": calls})
    return out


def analyze(ctx, holdout=None):
    k = {name: c["value"] for name, c in evidence(ctx, "describe")["constants"].items()}
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY,
             "context": {"root": os.path.relpath(ctx.root, ctx.out_dir), "fallback_active": ctx.fallback_active,
                         "mode": getattr(ctx, "mode", None)}}
    h_songs, problem = holdout_songs(ctx, holdout)
    if problem:
        ctx.check("holdout", "missing", problem)
        steps["context"]["holdout_problem"] = problem
    else:
        ctx.check("holdout", "ok", f"{len(h_songs)} holdout songs")
        steps["strata"] = {"H": stratum(ctx, k, "H", h_songs),
                           "M": stratum(ctx, k, "M", sorted((ctx.root / k["MAIN_SONGS"]).glob("*.mgl")))}
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    return evidence(ctx, "analyze", "--run", str(ctx.out_dir), "--mode", ctx.mode)["result"]
