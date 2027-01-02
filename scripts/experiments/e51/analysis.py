"""E51 theory-checker precision, recall and disagreement (MG-808, R6-179): the step list, run by run_experiment.py.

Round 7 MG-940 moved the analysis to C++ (tools/evidence/entries/e51.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`); the test split from one declared `studio theory fixtures generate --split test` call
   (checked against the frozen group hashes by `entry step --step passages`; the dev split is read from the repository);
2. per passage (labels in name order, LIMIT per planted rule and polarity): its note list and MGL file copied to split/,
   the voice rules checked from the note list (`theory check --notes`), cad.type from the MGL file (`--input`);
3. per R6-004 song and seed: `theory export-notes`, then the voice rules checked on the exported note list;
4. the frozen independent reference (theory_reference, unchanged, version 1) on every passage and exported song, its
   findings written as run files listed in steps.json with their sha256 (the analysis reads only listed files).
Then `mg_evidence entry analyze --entry E51` scores product, reference and the generator's exhaustive detector against
the construction labels and writes per-rule.json and disagreements.json. Constants: `mg_evidence entry describe`.
"""
import hashlib
import importlib.util
import json
import shutil
from pathlib import Path

import validity

EVIDENCE_ENTRY = "E51"
ANALYSIS_VERSION = 2  # MG-4624: counts the planted near misses ("hard_negative"); the recorded run is version 1


def reference():
    path = Path(validity.__file__).resolve().parent / "theory_reference" / "theory_reference.py"
    spec = importlib.util.spec_from_file_location("e51_theory_reference", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def check(ctx, args):
    ctx.studio("release", "midigenesis_ws", ["theory", "check"] + args + ["--json"])
    return ctx.calls


def write_reference(ctx, ref, notes, name):
    """The reference's findings on one note list, as a listed run file (path and sha256)."""
    doc = json.loads(Path(notes).read_text(encoding="utf-8"))
    p = ctx.out_dir / "reference" / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(json.dumps(ref.check(doc, version=1)["findings"], indent=1, sort_keys=True).encode("utf-8"))
    return {"path": p.relative_to(ctx.out_dir).as_posix(), "sha256": hashlib.sha256(p.read_bytes()).hexdigest()}


def passages(ctx, ref, steps, plan):
    split_dir = ctx.out_dir / "split"
    split_dir.mkdir(parents=True, exist_ok=True)
    source = Path(plan["source"])
    for p in plan["passages"]:
        shutil.copyfile(source / p["notes"], split_dir / p["notes"])
        row = {"passage_id": p["passage_id"], "voice_call": None, "cad_call": None}
        if p["voice"]:
            row["voice_call"] = check(ctx, ["--notes", str(split_dir / p["notes"]), "--rules", ",".join(p["voice"])])
        if p["cad"]:
            shutil.copyfile(source / p["mgl"], split_dir / p["mgl"])
            row["cad_call"] = check(ctx, ["--input", str(split_dir / p["mgl"]), "--rules", "cad.type"])
        row["reference"] = write_reference(ctx, ref, split_dir / p["notes"], f"{p['passage_id']}.json")
        steps["passages"].append(row)


def songs(ctx, ref, steps, k):
    for song in k["SONGS"]:
        for seed in k["SONG_SEEDS"]:
            out = ctx.out_dir / "songs" / f"{song}_s{seed}.notes.json"
            out.parent.mkdir(parents=True, exist_ok=True)
            code, env = ctx.studio("release", "midigenesis_ws", [
                "theory", "export-notes", "--input", str(ctx.root / k["SONG_DIR"] / f"{song}.mgl"), "--seed", str(seed),
                "--out", str(out), "--json"])
            row = {"unit": f"{song}|s{seed}", "export_call": ctx.calls, "check_call": None, "reference": None,
                   "notes": out.relative_to(ctx.out_dir).as_posix()}
            if code is not None and env is not None and out.is_file():
                code, env = ctx.studio("release", "midigenesis_ws", ["theory", "check", "--notes", str(out), "--rules",
                                                                     ",".join(k["VOICE_RULES"]), "--json"])
                row["check_call"] = ctx.calls
                voice = (((env or {}).get("result") or {}).get("families") or {}).get("voice")
                if isinstance(voice, dict) and "error" not in voice:  # a refused check skips the reference (old order)
                    row["reference"] = write_reference(ctx, ref, out, f"songs/{song}_s{seed}.json")
            steps["songs"].append(row)


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    steps = {"root": str(ctx.root), "analysis_version": ANALYSIS_VERSION, "help_call": ctx.calls, "generate_call": None,
             "passages": [], "songs": []}
    ids = {c["id"] for c in ((catalog or {}).get("result") or {}).get("commands", [])}
    if not {"theory check", "theory export-notes"} <= ids:
        ctx.check("theory_commands", "missing", "no studio theory check/export-notes in this build (MG-757)")
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    if k["SPLIT"] != "dev":
        (ctx.out_dir / "split-gen").mkdir(parents=True, exist_ok=True)
        ctx.studio("release", "midigenesis_ws", ["theory", "fixtures", "generate", "--split", k["SPLIT"], "--out",
                                                 str(ctx.out_dir / "split-gen"), "--json"], timeout=3600, keep=False)
        steps["generate_call"] = ctx.calls
    plan = ctx.entry_step(EVIDENCE_ENTRY, "passages", steps)
    if plan["bad_groups"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    ref = reference()
    passages(ctx, ref, steps, plan)
    songs(ctx, ref, steps, k)
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
