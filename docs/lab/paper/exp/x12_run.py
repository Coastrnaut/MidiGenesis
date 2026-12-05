"""Paper experiments X1 (determinism) and X2 (brief-constraint adherence, prose vs structured), as preregistered.

usage: python -I x12_run.py EXE BRIEFS.json OUTDIR FIXTURE_DIR...
Writes OUTDIR/x2_runs.jsonl (one line per generation with its project summary), OUTDIR/x1_pairs.jsonl and
OUTDIR/attempts.jsonl (every command). Analysis is separate (x12_analyze.py).
Every generated song is also kept in out/experiments/paper-x12/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py).
"""
import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))  # docs/lab: keep_songs
from common import PC, canonical_events, load_project, run, sha256, summary  # noqa: E402
from keep_songs import Songs, command_of  # noqa: E402

SEEDS = [1, 2, 3]


def gen(exe, args, out_base, log):
    mid, proj = out_base + ".mid", out_base + ".mgproj"
    rec = run([exe, "generate", *args, "--out", mid, "--project", proj], log)
    ok = rec["rc"] == 0 and os.path.exists(mid) and os.path.exists(proj)
    return ok, mid, proj, rec


def main() -> int:
    exe, briefs_path, out = os.path.abspath(sys.argv[1]), sys.argv[2], os.path.abspath(sys.argv[3])
    fixtures = sorted(f for d in sys.argv[4:] for f in glob.glob(os.path.join(d, "*.mgl")))
    os.makedirs(out, exist_ok=True)
    log = os.path.join(out, "attempts.jsonl")
    briefs = json.load(open(briefs_path, encoding="utf-8"))["briefs"]
    runs = open(os.path.join(out, "x2_runs.jsonl"), "w", encoding="utf-8")
    pairs = open(os.path.join(out, "x1_pairs.jsonl"), "w", encoding="utf-8")
    songs = Songs("paper-x12")
    for b in briefs:
        key_arg = f"{b['tonic']}:{b['mode']}"
        for s in SEEDS:
            arms = {
                "prose": ["--prompt", b["prose"], "--seed", str(s)],
                "structured": ["--preset", b["preset"], "--tempo", str(b["tempo"]), "--key", key_arg, "--seed", str(s)],
            }
            for arm, args in arms.items():
                base = os.path.join(out, "gen", f"{b['brief_id']}_{arm}_s{s}")
                os.makedirs(os.path.dirname(base), exist_ok=True)
                ok, mid, proj, rec = gen(exe, args, base, log)
                row = {"brief_id": b["brief_id"], "arm": arm, "seed": s, "ok": ok, "rc": rec["rc"],
                       "stderr_tail": rec["stderr_tail"][-200:]}
                if ok:
                    songs.keep(mid, arm, b["brief_id"], s, command=command_of(rec["argv"]), sources=[proj])
                    sm = summary(load_project(proj))
                    row.update(sm)
                    row["mid_sha256"] = sha256(mid)
                    row["sat_tempo"] = sm["tempo_bpm"] is not None and abs(sm["tempo_bpm"] - b["tempo"]) <= 1
                    row["sat_key"] = sm["key_tonic_pc"] == PC[b["tonic"]] and sm["key_mode"] == b["mode"]
                    row["sat_metre"] = sm["metre"] == b["metre"]
                    row["sat_duration"] = abs(sm["duration_s"] - b["duration_s"]) <= 0.10 * b["duration_s"]
                runs.write(json.dumps(row) + "\n")
                runs.flush()
                if arm == "prose":  # X1: an independent second process with identical input
                    ok2, mid2, proj2, rec2 = gen(exe, args, base + "_rerun", log)
                    if ok2:
                        songs.keep(mid2, arm, b["brief_id"] + "_rerun", s, command=command_of(rec2["argv"]),
                                   sources=[proj2])
                    pr = {"kind": "generate", "input": f"{b['brief_id']}_prose", "seed": s, "ok": ok and ok2}
                    if ok and ok2:
                        pr["identical_bytes"] = sha256(mid) == sha256(mid2)
                        pr["identical_events"] = canonical_events(load_project(proj)) == canonical_events(load_project(proj2))
                    pairs.write(json.dumps(pr) + "\n")
                    pairs.flush()
    for f in fixtures:
        name = os.path.splitext(os.path.basename(f))[0]
        for s in SEEDS:
            outs = []
            for rep in ("a", "b"):
                base = os.path.join(out, "mgl", f"{name}_s{s}_{rep}")
                os.makedirs(os.path.dirname(base), exist_ok=True)
                rec = run([exe, "mgl", "compile", os.path.abspath(f), "--out", base + ".mid", "--seed", str(s),
                           "--project", base + ".mgproj"], log)
                outs.append((rec["rc"] == 0 and os.path.exists(base + ".mid"), base))
                if outs[-1][0]:
                    songs.keep(base + ".mid", "mgl", f"{name}_{rep}", s, command=command_of(rec["argv"]),
                               sources=[f, base + ".mgproj"])
            pr = {"kind": "mgl_compile", "input": name, "seed": s, "ok": outs[0][0] and outs[1][0]}
            if pr["ok"]:
                pr["identical_bytes"] = sha256(outs[0][1] + ".mid") == sha256(outs[1][1] + ".mid")
                pr["identical_events"] = (canonical_events(load_project(outs[0][1] + ".mgproj"))
                                          == canonical_events(load_project(outs[1][1] + ".mgproj")))
            pairs.write(json.dumps(pr) + "\n")
            pairs.flush()
    print("done")
    return 0


if __name__ == "__main__":
    sys.exit(main())
