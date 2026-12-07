"""MG-909 planted analysis (research.r7_recording_step): a census through the shared run_experiment.py helpers. It makes
several studio calls in a known order (two `info`, one `stats paired`, one `stats proportion`), writes one file, and
reads every recorded file of its run back through ctx.recorded. Dev or synthetic inputs only, never of record."""
import json

import run_experiment as R


def analyze(ctx):
    song = str(ctx.root / "song.json")
    seed = ctx.seeds[0] if ctx.seeds else 7
    info = [R.S(ctx, "info", input=song, clock="2026-01-01T00:00:00Z", seed=seed) for _ in range(2)]
    paired = R.paired_test(ctx, [0.5, 1.2, 0.3, 0.8, 1.5, 0.2, 0.9, 0.4, 1.1, 0.7, 0.6, 1.3])
    share = R.proportion_test(ctx, k=3, n=20)
    results = info + [paired, share]
    R.write(ctx, "planted.json", {"methods": [paired and paired.get("method"), share and share.get("schema")]})
    listing = R.read_listing(ctx.out_dir / R.RECORDED_INDEX)
    read_back = sum(ctx.recorded(line["path"]) is not None for line in listing)
    ok = sum(r is not None for r in results)
    return {"outcome": "support" if ok == len(results) and read_back == len(listing) else "contrary",
            "primary": {"metric": "share of helper calls with a result (census)", "estimate": ok / len(results),
                        "interval": None, "p_raw": None, "mde": "not_applicable (census of a planted set)",
                        "n": len(results)},
            "secondaries": [{"read_back": read_back, "listed": len(listing),
                             "recorded": json.dumps([line["path"] for line in listing])}]}
