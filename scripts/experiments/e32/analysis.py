"""E32 near-duplicate guard calibration and album duplicate rate (MG-792, R6-105): the step list, run by
run_experiment.py.

Round 7 MG-942 moved the analysis to C++ (tools/evidence/entries/e32.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists each call with its unit and step in steps.json:
1. the studio catalog (`--help`); `mg_evidence entry analyze --entry E32 --stage route` then checks the catalog and the
   frozen fixtures (ROUTE) and refuses the run (`not_run`, every missing item named) before any other call;
2. per R6-004 song, 10 planted copies (5 types x 2 seeds, `studio lab plant`), one album with the original and every
   copy (`album create`, `album add-track --song`) and the MG-746 guard (`album duplicates`);
3. per frozen fixture pair the route stage returns (intended-reuse and unrelated negatives), one album of the pair;
4. per E31 arm-A album brief, guard off and on, and seed: `studio auto album`, then (when it ran) `album check` on the
   album it stored (MG-1111) and `album duplicates`.
Chore C58: each album and `auto album` project is first created with `midigenesis_ws import BASE --into DIR --format
mgl --seed 20261203` (ctx.workspace_import, as E06 and E60; a setup step, not a studio call, so steps.json is
unchanged). The old list never created them, so every album call was refused (ws.cli.not_found). BASE is a one-bar
song with no notes, as E31's arms B and C import: it is never an album track (a track equal to the main song is
refused as ws.service.noop) and no registered song is read for the setup.
Then the full analysis replays the old exclusion rule over the recorded calls and grades the run: per-fold calibration
of the scale factor k (reuse false-flag share <= 0.05), 2-fold cross-fit, primary mean per-song recall against 0.8
(one-sided cluster_mean_t, raw p; Holm runs in R6-090), secondaries and the outcome. Constants: `mg_evidence entry
describe --entry E32`; the runner lists RAW_TABLE_NOT_REPRESENTABLE (chore C35) from it. Rules:
specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/.
"""
import json

EVIDENCE_ENTRY = "E32"  # the runner reads constants and the raw-table reason from `entry describe`
IMPORT_SEED = 20261203  # the import seed of E06 and E60
BASE = 'MGL 1\nCOMPOSITION "E32 base"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 1 BARS { TYPE VERSE; ENERGY 0.5 }\n'


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def call(ctx, steps, unit, step, args):
    """One studio call, listed in steps.json with its unit and step; True when it exited 0."""
    code, _ = ctx.studio("release", "midigenesis_ws", args)
    steps["calls"].append({"call": ctx.calls, "unit": unit, "step": step})
    return code == 0


def album(ctx, steps, unit, project, album_file, tracks):
    """Create the project (C58), an album from `album_file`, add each (id, song file), run the guard (stops at the first
    failure)."""
    ctx.workspace_import("release", project.parents[1] / "base.mgl", project, IMPORT_SEED)  # work/albums/<unit>
    if not call(ctx, steps, unit, "album_create", ["album", "create", "--project", str(project), "--file",
                                                   str(album_file)]):
        return
    for tid, song in tracks:
        if not call(ctx, steps, unit, "add_track", ["album", "add-track", "--project", str(project), "--song",
                                                    str(song), "--id", tid]):
            return
    call(ctx, steps, unit, "duplicates", ["album", "duplicates", "--project", str(project)])


def entry(ctx, steps, *extra):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode, *extra])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]


def analyze(ctx):
    k, root, work = constants(ctx), ctx.root, ctx.out_dir / "work"
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "calls": [],
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"}}
    call(ctx, steps, "catalog", "catalog", ["--help"])
    route = entry(ctx, steps, "--stage", "route")
    if route.get("outcome") == "not_run":
        ctx.check("route", "refused", route["reason"].split(": ", 1)[1])
        return route
    ctx.check("route", "passed", "studio steps and fixtures present")
    work.mkdir(parents=True, exist_ok=True)
    (work / "base.mgl").write_text(BASE, encoding="utf-8")
    for song in k["SONGS"]:  # 2. planted copies, one album per song
        src, copies = root / k["SONG_DIR"] / f"{song}.mgl", []
        for t in k["TYPES"]:
            for seed in k["PLANT_SEEDS"]:
                cid = f"{t.replace('_', '-')}-{seed}"
                out = work / "plant" / song / f"{cid}.mgproj"
                out.parent.mkdir(parents=True, exist_ok=True)
                if call(ctx, steps, f"{song}|{t}|{seed}", "plant", ["lab", "plant", "--song", str(src), "--transform",
                                                                    t, "--level", "1", "--seed", str(seed),
                                                                    "--out", str(out)]):
                    copies.append((cid, out))
        album(ctx, steps, f"{song}|album", work / "albums" / song, root / k["POSITIVE_ALBUM"], [("orig", src)] + copies)
    for g in route["pairs"]:  # 3. the fixture's negatives inside the 24 songs
        album(ctx, steps, f"{g['id']}|album", work / "albums" / g["id"], root / g["album"],
              [("a", root / g["a"]), ("b", root / g["b"])])
    for rel in route["briefs"]:  # 4. part 2: album briefs x guard x seed
        brief = root / rel
        for guard in ("off", "on"):
            for seed in k["ALBUM_SEEDS"]:
                unit, project = f"{brief.stem}|{guard}|{seed}", work / "auto" / brief.stem / guard / str(seed)
                ctx.workspace_import("release", work / "base.mgl", project, IMPORT_SEED)
                if call(ctx, steps, unit, "auto_album", ["auto", "album", "--project", str(project), "--album-brief",
                                                         str(brief), "--provider", "offline", "--seed", str(seed),
                                                         "--guard", guard]):
                    call(ctx, steps, unit + "|album", "album", ["album", "check", "--project", str(project)])  # MG-1111
                    call(ctx, steps, unit + "|duplicates", "duplicates", ["album", "duplicates", "--project",
                                                                          str(project)])
    return entry(ctx, steps)
