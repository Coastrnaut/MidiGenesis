"""Shared helper of the planted MG-786 analyses: one studio CLI `info` call on the planted song, reported as a census.
The runner puts scripts/experiments on sys.path before it loads an analysis."""


def census(ctx):
    code, env = ctx.studio("release", "midigenesis_studio_core",
                           ["info", "--input", str(ctx.root / "song.json"), "--clock", "2026-01-01T00:00:00Z"])
    ok = code == 0 and bool(env and env.get("ok"))
    return {"outcome": "support" if ok else "contrary",
            "primary": {"metric": "share of studio calls that exit 0 with ok true (census)", "estimate": 1.0 if ok else 0.0,
                        "interval": None, "p_raw": None, "mde": "not_applicable (census of a frozen set)", "n": 1}}
