"""E60 X4c stale-base refusal on planted edit cases (MG-816, R6-225): registered analysis, run by run_experiment.py.

A by-construction check. The frozen case set (cases.json beside this file, made by make_cases(): 8 workspaces from the
R6-004 songs x 3 classes x 5 cases, class order shuffled per workspace with seed 20261203) is run on the release build.
Each workspace is imported from its song (`midigenesis_ws import`, the catalog's documented workspace setup); each case
reads the head (`studio info`) and the note ids (`studio snapshot --out song.json`) and applies one note edit with
`studio edit apply --ops FILE --base-revision BASE` (R6-067):
  control          base = head; expected: committed.
  stale_disjoint   an intervening edit of note A commits first; the case edits note B (B != A) against the old base;
                   expected: refused with ws.service.stale (the documented property, 1.0 by construction).
  stale_conflict   as above but the case edits note A itself; expected: refused.
Primary: refusal rate on stale_disjoint cases. Counts and proportions only: no test, no interval, no p.

Outcome (spec FR-006): not_estimable when a case is not observed; contrary when a stale case commits or a control case
is refused (the falsifier); support otherwise.
"""
import json
import random
import shutil
import tempfile
from pathlib import Path

SONGS = "tests/fixtures/r6/main/songs"
SONG_IDS = [f"main-{n:02d}" for n in (1, 4, 7, 10, 13, 16, 19, 22)]
CLASSES = ("control", "stale_disjoint", "stale_conflict")
PER_CLASS = 5
SEED = 20261203
CASES = Path(__file__).resolve().parent / "cases.json"
DEVIATIONS = [
    "E60 method note: workspaces are created with `midigenesis_ws import SONG --into DIR --format mgl --seed 20261203` "
    "(the studio catalog's documented setup for a {project}; no studio command creates a workspace), run by the "
    "runner's ctx.workspace_import; the head is read with `studio info` and edits go through `studio edit apply`.",
    "E60 method note: the entry's `studio do` is read as the studio CLI; every edit uses the R6-067 edit-op command "
    "`studio edit apply --ops FILE --base-revision BASE`, the studio command that takes a base revision.",
]


def make_cases(song_ids=None, per_class=None):
    """The frozen case set: per workspace, PER_CLASS cases of each class in a seeded random order."""
    out = []
    for song in song_ids or SONG_IDS:
        order = [c for c in CLASSES for _ in range(per_class or PER_CLASS)]
        random.Random(f"{SEED}|{song}").shuffle(order)
        out += [{"case": f"{song}#{i + 1:02d}", "workspace": song, "class": cls, "note_rank": 3 * i}
                for i, cls in enumerate(order)]
    return {"schema": "midigenesis.r6.e60_cases.v1", "seed": SEED, "classes": list(CLASSES), "cases": out}


def call(ctx, args):
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ((env or {}).get("error") or {}).get("code")


def editable(ctx, ws, tmp):
    """(head revision, [(note id, velocity)] of unlocked notes on unlocked tracks) or (None, None)."""
    code, env, _ = call(ctx, ["info", "--project", str(ws)])
    head = (((env or {}).get("result") or {}).get("head") or {}).get("revision") if code == 0 else None
    snap = tmp / "song.json"
    code, _, _ = call(ctx, ["snapshot", "--project", str(ws), "--out", str(snap), "--overwrite"])
    if head is None or code != 0 or not snap.is_file():
        return None, None
    tracks = json.loads(snap.read_text(encoding="utf-8")).get("tracks") or []
    notes = sorted((n[0], n[4]) for t in tracks if not t.get("locked") for n in t.get("notes") or [] if not n[6])
    return head, notes


def apply(ctx, ws, tmp, note, velocity, base, tag):
    ops = tmp / f"ops-{tag}.json"
    ops.write_text(json.dumps([{"op": "modify", "note": note, "velocity": velocity}]), encoding="utf-8")
    code, env, err = call(ctx, ["edit", "apply", "--project", str(ws), "--ops", str(ops), "--base-revision", base])
    return code, env, err


def crashed(ctx, key, code, env):
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(key, "timeout" if code is None else f"crash exit {code}")
        return "excluded:timeout" if code is None else f"excluded:exit {code}"
    return None


def run_case(ctx, ws, tmp, case):
    row = dict(case, status="observed", committed=None, error_code=None)
    head, notes = editable(ctx, ws, tmp)
    if not notes or len(notes) < 2:
        return dict(row, status="not_observed: no head or fewer than two editable notes")
    a = notes[case["note_rank"] % len(notes)]
    b = notes[(case["note_rank"] + 1) % len(notes)]
    base = head
    if case["class"] != "control":  # the intervening change that makes `base` stale
        code, env, err = apply(ctx, ws, tmp, a[0], a[1] % 126 + 1, head, case["case"] + "-intervening")
        bad = crashed(ctx, case["case"] + "|intervening", code, env)
        if bad or code != 0:
            return dict(row, status=bad or f"not_observed: intervening edit refused ({err})")
    target = a if case["class"] in ("control", "stale_conflict") else b
    code, env, err = apply(ctx, ws, tmp, target[0], (target[1] + 50) % 126 + 1, base, case["case"])
    bad = crashed(ctx, case["case"], code, env)
    if bad:
        return dict(row, status=bad)
    return dict(row, committed=code == 0 and bool((env or {}).get("ok")), exit=code, error_code=err)


def rate(rows, key):
    seen = [r for r in rows if r["status"] == "observed"]
    k = sum(1 for r in seen if r[key])
    return {"count": k, "of": len(seen), "rate": round(k / len(seen), 6) if seen else None}


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    frozen = json.loads(CASES.read_text(encoding="utf-8"))
    if frozen != make_cases():
        return {"outcome": "not_estimable", "reason": "cases.json differs from make_cases() (the frozen case set)",
                "coverage": [{"file": CASES.name, "status": "differs"}]}
    rows = []
    tmp = Path(tempfile.mkdtemp(prefix="e60-"))
    try:
        for song in SONG_IDS:
            ws, wtmp = tmp / f"ws-{song}", tmp / f"t-{song}"
            wtmp.mkdir()
            code, env = ctx.workspace_import("release", ctx.root / SONGS / f"{song}.mgl", ws, SEED)
            cases = [c for c in frozen["cases"] if c["workspace"] == song]
            if code != 0:
                bad = crashed(ctx, f"import {song}", code, env) or f"not_observed: import exit {code}"
                rows += [dict(c, status=bad, committed=None, error_code=None) for c in cases]
                continue
            rows += [run_case(ctx, ws, wtmp, c) for c in cases]
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    for r in rows:
        r["refused"] = r["committed"] is False
    by = {c: [r for r in rows if r["class"] == c] for c in CLASSES}
    codes = {c: {} for c in CLASSES}
    for r in rows:
        if r["status"] == "observed" and r["refused"]:
            codes[r["class"]][str(r["error_code"])] = codes[r["class"]].get(str(r["error_code"]), 0) + 1
    per_ws = {s: {c: sum(1 for r in by[c] if r["workspace"] == s and r["status"] == "observed") for c in CLASSES}
              for s in SONG_IDS}
    (ctx.out_dir / "cases.json").write_bytes(CASES.read_bytes())  # the frozen set beside its results
    (ctx.out_dir / "cases-result.json").write_text(json.dumps(rows, indent=1, sort_keys=True), encoding="utf-8")
    primary = rate(by["stale_disjoint"], "refused")
    secondary = {"stale_conflict_refusal": rate(by["stale_conflict"], "refused"),
                 "control_commit": rate(by["control"], "committed"), "refusal_codes": codes,
                 "per_workspace": per_ws, "cases": len(rows),
                 "property": "documented: src/workspace/service.cpp refuses every change whose base differs from the "
                             "branch head (ws.service.stale); the stale_disjoint rate is 1.0 by construction"}
    coverage = [{"case": r["case"], "class": r["class"], "status": r["status"]} for r in rows]
    if any(r["status"] != "observed" for r in rows):
        n = sum(r["status"] != "observed" for r in rows)
        return {"outcome": "not_estimable", "reason": f"incomplete census: {n} case(s) not observed",
                "coverage": coverage, "secondary": secondary}
    defects = [r["case"] for r in rows if (r["class"] != "control" and r["committed"]) or
               (r["class"] == "control" and not r["committed"])]
    res = {"outcome": "contrary" if defects else "support",
           "primary": {"metric": "refusal rate on stale-but-non-conflicting cases (documented property 1.0)",
                       "estimate": primary["rate"], "refused": primary["count"], "n_units": primary["of"],
                       "mde": "not_applicable: by-construction census of a frozen case set (no interval, no p)"},
           "secondary": secondary, "coverage": coverage}
    if defects:
        res["reason"] = "design deviation (defect): " + ", ".join(defects[:10])
    return res
