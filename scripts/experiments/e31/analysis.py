"""E31 album coherence: album loop vs shared bible vs independent songs (MG-788, R6-104): the step list, run by
run_experiment.py.

Round 7 MG-937 moved the analysis to C++ (tools/evidence/entries/e31.cpp). This file derives the album briefs (album
i = songs main-i..main-(i+5), wrapping at 24; keys and tempos from the songs' KEY and TEMPO lines) and makes the
studio calls of the registered analysis, in the old order, per brief and the runner's first SEEDS_USED seeds:
arm A `studio auto album` (then `auto log`, the song exports, `album links`); arms B (shared bible) and C (widest valid
bible) `album create`, `album add-track` per song, `album arc`, `album relations`, `album duplicates`, `album links`
and the exports. A failed step ends its arm, as before; a build without `auto album` ends the run. steps.json lists
the call numbers and the workspace-import exits; `mg_evidence entry analyze --entry E31` reads the recorded results
(MG-909) and writes albums.json, conformance.json, orders.json, raw.json and the result. Constants and deviations:
`mg_evidence entry describe --entry E31`.
"""
import json
import os
import re
import shutil
import tempfile
from pathlib import Path

EVIDENCE_ENTRY = "E31"  # the runner reads the deviations from `entry describe`
BASE = 'MGL 1\nCOMPOSITION "E31 base"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 1 BARS { TYPE VERSE; ENERGY 0.5 }\n'


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def song_fields(text):
    key = re.search(r"^KEY\s+([A-G][#b]?)_(MAJOR|MINOR)\s*$", text, re.M)
    tempo = re.search(r"^TEMPO\s+(\d+)", text, re.M)
    return (f"{key.group(1)} {key.group(2).lower()}" if key else "C major"), int(tempo.group(1)) if tempo else 120


def album_briefs(root, k):
    """The derived album briefs: id, songs, related pairs, the mg.album/1 album and the MGL plan per track."""
    out, ids = [], k["SONG_IDS"]
    for i in range(k["ALBUMS"]):
        songs = [ids[(i + j) % len(ids)] for j in range(k["TRACKS"])]
        texts = {s: (root / k["SONGS"] / f"{s}.mgl").read_text(encoding="utf-8") for s in songs}
        tracks = [dict(zip(("id", "title", "key", "tempo", "energy"), (f"t{j + 1}", s, *song_fields(texts[s]), 0.5)))
                  for j, s in enumerate(songs)]
        album = {"schema": "mg.album/1", "title": f"E31 album {i + 1:02d}", "concept": "E31 derived album brief",
                 "bible": {"motifs": [], "harmonic_signature": "", "palette": [], "tempo_band": {"min": 60, "max": 180},
                           "keys": sorted({t["key"] for t in tracks})},
                 "arc_template": "classic-v1", "margin": 0.05, "tracks": tracks}
        out.append({"id": f"album-{i + 1:02d}", "songs": songs, "album": album, "plans": {t["id"]: texts[t["title"]] for t in tracks},
                    "related": [p for p in k["RELATED"] if p[0] in songs and p[1] in songs]})
    return out


def call(ctx, args):
    """One studio call: (exit, envelope, error code, its MG-909 call number)."""
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ((env or {}).get("error") or {}).get("code"), ctx.calls


def keep(ctx, ws, branches, arm, b, seed, tmp, rec):
    for j, branch in enumerate(branches):
        out = tmp / f"export-{b['id']}-{seed}-{arm}-{j}"
        out.mkdir(parents=True, exist_ok=True)
        code, *_ = call(ctx, ["export", "--project", str(ws), "--branch", branch, "--format", "mid", "--out", str(out), "--overwrite"])
        mids = sorted(out.glob("*.mid")) if code == 0 else []
        if mids:
            ctx.keep_song(mids[0], arm, f"{b['id']}-{b['songs'][j]}", seed, command=f"studio export --branch {branch}")


def arm(ctx, b, seed, tmp, name, root):
    """The calls of one arm in the old order; a failed step ends the arm. Returns its call record."""
    ws, rec = tmp / f"ws-{b['id']}-{seed}-{name}", {}
    if name != "A":
        (tmp / "base.mgl").write_text(BASE, encoding="utf-8")
    rec["import"], _ = ctx.workspace_import("release", root / f"{b['songs'][0]}.mgl" if name == "A" else tmp / "base.mgl", ws, seed)
    if rec["import"] != 0:
        return rec
    if name == "A":
        (tmp / f"{b['id']}-A.json").write_text(json.dumps({"schema": "mg.auto.album_brief/1", "album": b["album"], "plans": b["plans"]}), encoding="utf-8")
        code, env, err, rec["auto_album"] = call(ctx, ["auto", "album", "--project", str(ws), "--album-brief", str(tmp / f"{b['id']}-A.json"), "--provider", "offline", "--seed", str(seed)])
        if code != 0:
            rec["unknown_command"] = code not in (None, 1) and env is not None and err == "studio.usage.unknown_command"
            return rec
        r = env["result"]
        rec["auto_log"] = call(ctx, ["auto", "log", "--project", str(ws), "--run", str(r.get("log_run"))])[3]
        keep(ctx, ws, r.get("track_branches") or [], "A", b, seed, tmp, rec)
        rec["links"] = call(ctx, ["album", "links", "--project", str(ws)])[3]
        return rec
    album = b["album"] if name == "B" else dict(b["album"], bible={"motifs": [], "harmonic_signature": "", "palette": [], "tempo_band": {"min": 20, "max": 300}, "keys": b["album"]["bible"]["keys"]})
    (tmp / f"{b['id']}-{name}.json").write_text(json.dumps(album), encoding="utf-8")
    code, _, _, rec["create"] = call(ctx, ["album", "create", "--project", str(ws), "--file", str(tmp / f"{b['id']}-{name}.json")])
    rec["adds"] = []
    for j, s in enumerate(b["songs"] if code == 0 else []):
        code, _, _, n = call(ctx, ["album", "add-track", "--project", str(ws), "--mgl", str(root / f"{s}.mgl"), "--id", f"t{j + 1}"])
        rec["adds"].append(n)
        if code != 0:
            return rec
    if rec["adds"]:
        for step, args in (("arc", ["--order-profile", "classic-v1"]), ("relations", []), ("duplicates", []), ("links", [])):
            rec[step] = call(ctx, ["album", step, "--project", str(ws)] + args)[3]
        keep(ctx, ws, [f"album-{t['id']}" for t in b["album"]["tracks"]], name, b, seed, tmp, rec)
    return rec


def analyze(ctx):
    k = constants(ctx)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "briefs": [], "cells": [],
             "context": {"no_release": "release" not in ctx.bin_dirs, "fallback_active": ctx.fallback_active}}
    if "release" in ctx.bin_dirs:
        briefs, root, tmp = album_briefs(ctx.root, k), ctx.root / k["SONGS"], Path(tempfile.mkdtemp(prefix="e31-"))
        steps["briefs"] = [{x: b[x] for x in ("id", "songs", "related")} for b in briefs]
        try:
            for b in briefs:
                for s in ctx.seeds[:k["SEEDS_USED"]]:
                    c = {"album": b["id"], "seed": int(s), "seed_raw": s, "related": bool(b["related"]), "arms": {}}
                    steps["cells"].append(c)
                    c["arms"]["A"] = arm(ctx, b, int(s), tmp, "A", root)
                    if c["arms"]["A"].get("unknown_command"):
                        raise StopIteration
                    for name in ("B", "C"):
                        c["arms"][name] = arm(ctx, b, int(s), tmp, name, root)
        except StopIteration:
            pass
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir), "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
