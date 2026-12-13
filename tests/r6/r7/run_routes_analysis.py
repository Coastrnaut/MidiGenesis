"""MG-951 stand-in analysis (test-only, planted as E93's analysis.py by mg_core_tests r7_run_harness --case run_entry,
MG-1083c2): one call through every Context route, so the two runners' run folders can be compared byte for byte. Dev
fixtures and synthetic data only."""
import hashlib
import json
import shutil
from pathlib import Path


def analyze(ctx):
    rows = []
    rows.append({"route": "recorded before any call", "bytes": ctx.recorded("recorded/call-0001.json")})
    song = ctx.root / "song.json"
    mgl = ctx.root / "song.mgl"
    tmp = ctx.root.parent / "routes-tmp"  # the same path in both runners' runs (a temp name would differ)
    shutil.rmtree(tmp, ignore_errors=True)
    tmp.mkdir()
    try:
        code, env = ctx.studio("release", "midigenesis_studio_core",
                               ["info", "--input", str(song), "--clock", "2026-01-01T00:00:00Z", "--seed", "7"])
        rows.append({"route": "studio info", "exit": code, "ok": bool(env and env.get("ok"))})
        code, env = ctx.studio("release", "midigenesis_studio_core",
                               ["snapshot", "--input", str(song), "--out", str(tmp / "plan.mid"), "--clock",
                                "2026-01-01T00:00:00Z", "--seed", "7"])
        rows.append({"route": "studio snapshot kept", "exit": code})
        code, env = ctx.studio("release", "midigenesis_studio_core",
                               ["info", "--input", str(song), "--clock", "2026-01-01T00:00:00Z", "--seed", "8"],
                               env={"MG_R7_PERTURB": "1"}, cwd=str(tmp), label="env-and-cwd")
        rows.append({"route": "studio perturbed", "exit": code})
        data = ctx.recorded("recorded/call-0001.json")
        rows.append({"route": "recorded ok", "bytes": len(data) if data is not None else None})
        for bad in ("recorded/call-0099.json", "recorded/../manifest.json"):
            rows.append({"route": "recorded refused", "path": bad, "bytes": ctx.recorded(bad)})
        try:
            ctx.studio("release", "midigenesis", ["info"])
        except ValueError as e:
            ctx.log(f"ValueError: {e}")
        try:
            ctx.studio("no-such-config", "midigenesis_studio_core", ["info"])
        except RuntimeError as e:
            ctx.log(f"RuntimeError: {e}")
        ws = tmp / "ws"
        code, env = ctx.workspace_import("release", mgl, ws, 7)
        rows.append({"route": "workspace import", "exit": code, "ok": bool(env and env.get("ok"))})
        code, res = ctx.mcp("release", ws, [("song.read", {"include_score": False}), ("no.such.tool", {})])
        rows.append({"route": "mcp", "exit": code, "answers": len(res or [])})
        code, text = ctx.legacy("release", ["--help"])
        rows.append({"route": "legacy", "exit": code, "has_text": bool(text)})
        kept1 = ctx.keep_song(tmp / "plan.mid", "A", "u1", 7, model="m", command="planted", sources=(mgl,))
        # MG-3154: another song under the same arm, unit and seed (one byte more; the writers never read the notes)
        (tmp / "plan2.mid").write_bytes((tmp / "plan.mid").read_bytes() + b"\0")
        kept2 = ctx.keep_song(tmp / "plan2.mid", "A", "u1", 7)
        shutil.copyfile(tmp / "plan.mid", tmp / "plan3.mid")  # the first song once more, with the same bytes
        kept3 = ctx.keep_song(tmp / "plan3.mid", "A", "u1", 7)
        rows.append({"route": "keep_song", "first": kept1.name if kept1 else None,
                     "second": kept2.name if kept2 else None, "third": kept3.name if kept3 else None})
        p = ctx.song_path("B arm", "u/2", 9, ".mgl")
        shutil.copyfile(mgl, p)
        rows.append({"route": "song_path", "name": p.name, "kept": ctx.keep_song(p, "B arm", "u/2", 9) is not None})
        _call_log(ctx)
        _tamper_and_read(ctx, rows)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    ctx.exclude("unit 3", "technical failure: planted (pre-declared exclusion)")
    ctx.check("planted_step", "ok", "a check line from the analysis")
    ctx.log("planted note with ünïcode")
    return {"outcome": "support",
            "primary": {"metric": "planted route census", "estimate": 1.0, "interval": None, "p_raw": None,
                        "mde": "not_applicable (census of a frozen set)", "n": len(rows)},
            "secondaries": rows}


def _tamper_and_read(ctx, rows):
    """The other three read_recorded refusals: a changed file, a removed file and a line of another run."""
    rec = ctx.out_dir / "recorded"
    (rec / "call-0002.json").write_bytes((rec / "call-0002.json").read_bytes() + b" ")
    (rec / "call-0003.json").unlink()
    data = b"{}"
    (rec / "call-0900.json").write_bytes(data)
    line = {"run_id": "another-run", "call": 900, "seq": 0, "path": "recorded/call-0900.json",
            "sha256": hashlib.sha256(data).hexdigest(), "program": "midigenesis_studio_core", "config": "release",
            "argv": ["midigenesis_studio_core", "studio", "info"], "exit": 0}
    with (rec / "index.jsonl").open("ab") as f:
        f.write((json.dumps(line, sort_keys=True) + "\n").encode("utf-8"))
    for path in ("recorded/call-0002.json", "recorded/call-0003.json", "recorded/call-0900.json"):
        rows.append({"route": "recorded refused", "path": path, "bytes": ctx.recorded(path)})


def _call_log(ctx):
    """New runner only (ForwardingContext): `run step call-log` against call_log_difference, into a side file."""
    if not hasattr(ctx, "_step"):
        return
    import run_experiment as R
    listing = R.read_listing(ctx.out_dir / "recorded" / "index.jsonl")
    calls = [{k: ln[k] for k in ("program", "config", "argv")} for ln in listing]
    cases = []
    for expected in (calls, calls + [calls[0]], list(reversed(calls)), calls[1:]):
        ans = ctx._step("call-log", {"expected": expected})
        cases.append({"old": R.call_log_difference(expected, listing), "new": ans.get("difference")})
    (ctx.root.parent / "calllog.json").write_text(json.dumps({"cases": cases}), encoding="utf-8")
