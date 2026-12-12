"""Lab: follow-up sweep around the only engine that came close to the target in sweep.py.
search_cadence_target already puts >= 0.85 of strong beats on chord tones; its full line is too stepwise
(0.9+) and its thinned line (DENSITY 0.5) too leapy. This fills in DENSITY 0.55..0.7 and the two phrase lengths
that never failed, at the song's REGISTER, seeds 1-3, and also tries `IN <section> { DENSITY 1 }`-free variants only
(plain track DENSITY). Metric results only: nobody listened to these outputs.
Usage: python -I refine.py [OUT_DIR]   (default C:/GIT/MidiGenesis/out/params-2026-12-02/refine)"""
import concurrent.futures as cf
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sweep  # noqa: E402

PHRASE_BARS = [2.0, 4.0]
DENSITIES = [0.55, 0.6, 0.65, 0.7]


def main(out):
    os.makedirs(out, exist_ok=True)
    sweep.SONGS_KEPT = sweep.Songs("params-refine")  # sweep.one() stores each song here; only sweep.main() set it before
    jobs = [(s, "search_cadence_target", {"phrase_bars": p}, d, "song", seed)
            for p in PHRASE_BARS for d in DENSITIES for s in sweep.SONGS for seed in sweep.SEEDS]
    print(f"{len(jobs)} runs", flush=True)
    with cf.ThreadPoolExecutor(max_workers=sweep.WORKERS) as ex:
        recs = list(ex.map(lambda j: sweep.one(j, out), jobs))
    with open(os.path.join(out, "runs.jsonl"), "w") as f:
        for r in recs:
            f.write(json.dumps(r) + "\n")
    sweep.write_summary(out, recs)
    for p in PHRASE_BARS:
        for d in DENSITIES:
            for s in sweep.SONGS:
                g = [r for r in recs if r["params"]["phrase_bars"] == p and r["density"] == d and r["song"] == s and not r["error"]]
                if g:
                    print(f"  phrase_bars={p:g} density={d:g} {s:22s} " + " ".join(
                        f"{k.split('.')[-1][:10]}={sweep.mean([r.get(k) for r in g]):.2f}"
                        for k in ["strong_ct", "melody.stepwise_ratio", "melody.interval_entropy", "melody.motif_recurrence"]))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "C:/GIT/MidiGenesis/out/params-2026-12-02/refine")
