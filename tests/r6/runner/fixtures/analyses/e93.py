import shutil
import tempfile
from pathlib import Path


def analyze(ctx):
    song = ctx.root / "song.json"
    tmp = Path(tempfile.mkdtemp(prefix="mg-e93-"))  # a song written to a temp folder is still kept by the runner
    calls = [["info", "--input", str(song), "--clock", "2026-01-01T00:00:00Z", "--seed", str(ctx.seeds[0] if ctx.seeds else 7)],
             ["snapshot", "--input", str(song), "--out", str(tmp / "reference_plan.mid"), "--clock",
              "2026-01-01T00:00:00Z", "--seed", "7"]]
    ok = 0
    rows = []
    try:
        for args in calls:
            code, env = ctx.studio("release", "midigenesis_studio_core", args)
            good = code == 0 and bool(env and env.get("ok"))
            ok += good
            rows.append({"command": args[0], "exit": code, "ok": good})
    finally:  # chore C49: removed on an exception too
        shutil.rmtree(tmp)  # chore C11: plain files only; a failed removal is reported, never silently left
    return {"outcome": "support" if ok == len(calls) else "contrary",
            "primary": {"metric": "share of studio calls that exit 0 with ok true (census)", "estimate": ok / len(calls),
                        "interval": None, "p_raw": None, "mde": "not_applicable (census of a frozen set)",
                        "n": len(calls)},
            "secondaries": rows}
