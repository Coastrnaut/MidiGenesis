"""E04 detector calibration (MG-770, R6-020): the step list, run by run_experiment.py.

Round 7 MG-943 moved the analysis to C++ (tools/evidence/entries/e04.cpp). This file only makes the studio calls of
the registered analysis, in the old order, lists each call with its unit and step in steps.json, and asks
`mg_evidence entry analyze --entry E04 --stage S` what to call:
1. the studio catalog (`--help`); stage catalog names any missing command (not_estimable, the old check line);
2. the MG-286 plans: the recorded sources absent from this checkout (corpus.missing_local_sources, as E29 and E57),
   else the recorded `studio corpus read`; stage plan writes plan.json: per (song, transform) the 4 cases and the
   negatives of sources a, b and c (c only with accepted MG-286 plans);
3. per case `lab plant` (frozen seed), and when it planted an occurrence `lab detect` (motif finder and development
   detector) and `screen` against the source song;
4. per (song, transform) with a level-1 planting, the negatives: its motif against music that does not hold it.
Then the full analysis replays the old exclusion rule over the recorded calls, writes cases.json and grades the run:
mean per-song recall of the motif finder against 0.8 (one-sided cluster_mean_t, raw p; Holm in R6-090), secondaries,
the refused plantings and their sensitivity (chore C36). Constants and the not-representable reason:
`mg_evidence entry describe --entry E04`. Rules: specs/770-*/contracts/e04-cases.md and
specs/943-mg-943-migrate-e50-e04-to-cli/.
"""
import json
import shutil

import corpus

EVIDENCE_ENTRY = "E04"  # the runner reads constants and RAW_TABLE_NOT_REPRESENTABLE from `entry describe`


def call(ctx, steps, step, args, unit):
    """One studio call, listed in steps.json with its step and unit; returns the exit code."""
    code, _ = ctx.studio("release", "midigenesis_ws", args)
    steps["calls"].append({"call": ctx.calls, "unit": unit, "step": step})
    return code


def entry(ctx, steps, *extra):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode, *extra])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]


def detect(ctx, steps, unit, song_file, labels):
    for det in ("motif", "development"):
        call(ctx, steps, "detect", ["lab", "detect", "--song", str(song_file), "--detector", det, "--labels",
                                    str(labels)], f"{unit}|{det}")


def screen(ctx, steps, unit, folder, ref_song, ref_file, score_file):
    folder.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(ref_file, folder / "ref.mgl")
    (folder / "refs.json").write_text(json.dumps({"schema": "midigenesis.screen_references/1", "sources": [
        {"label": ref_song, "provenance": "original", "file": "ref.mgl"}]}), encoding="utf-8")
    call(ctx, steps, "screen", ["screen", "--references", str(folder / "refs.json"), "--score", str(score_file)],
         unit + "|screen")


def analyze(ctx):
    ctx.out_dir.mkdir(parents=True, exist_ok=True)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "calls": [],
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"}}
    call(ctx, steps, "catalog", ["--help"], "catalog")
    cat = entry(ctx, steps, "--stage", "catalog")
    if cat["stop"]:
        ctx.check(*cat["check"])
        return cat["stop"]
    steps["mg286_missing"] = corpus.missing_local_sources(ctx.root)
    if not steps["mg286_missing"]:
        call(ctx, steps, "corpus", ["corpus", "read", "--root", str(ctx.root)], "corpus")
    work = ctx.out_dir / "cases"
    for g in entry(ctx, steps, "--stage", "plan")["groups"]:
        src = ctx.root / g["song_file"]
        for c in g["cases"]:
            d = work / c["id"]
            d.mkdir(parents=True, exist_ok=True)
            code = call(ctx, steps, "plant", ["lab", "plant", "--song", str(src), "--transform", g["transform"],
                                              "--level", str(c["level"]), "--seed", str(c["seed"]), "--out",
                                              str(d / "p.mgproj"), "--labels-out", str(d / "labels.json"),
                                              "--overwrite"], c["id"] + "|plant")
            if code != 0 or not json.loads((d / "labels.json").read_text(encoding="utf-8")).get("occurrences"):
                continue  # the analysis records the exclusion
            detect(ctx, steps, c["id"], d / "p.mgproj", d / "labels.json")
            screen(ctx, steps, c["id"], d / "screen", g["song"], src, d / "p.mgproj")
        labels = work / f"{g['song']}-{g['transform']}-L1" / "labels.json"
        if not labels.is_file():
            continue
        for n in g["negatives"]:
            detect(ctx, steps, n["id"], ctx.root / n["file"], labels)
            screen(ctx, steps, n["id"], work / "neg" / n["id"], g["song"], src, ctx.root / n["file"])
    return entry(ctx, steps)
