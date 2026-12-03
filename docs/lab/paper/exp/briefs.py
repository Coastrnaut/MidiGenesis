"""Paper held-out briefs (RP-029). Deterministic: seed 20261203, written before any paper experiment ran.

Each brief samples a genre preset without replacement from the CLI's 52 presets, a key (12 tonics x major/minor),
a tempo (the preset's default tempo scaled by a factor in [0.8, 1.2], rounded, clamped to 40..200), the preset's
metre, and a target duration in {60, 90, 120, 180} seconds. The prose text is written from a fixed template.
No brief is inspected or tuned against before the frozen analysis runs.

usage: python -I briefs.py PRESETS.tsv OUT.json   (PRESETS.tsv = output of `midigenesis presets`)
"""
import json
import random
import sys

TONICS = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
N = 24


def main() -> int:
    rows = []
    for line in open(sys.argv[1], encoding="utf-8"):
        parts = line.rstrip("\n").split("\t")
        if len(parts) >= 5:
            rows.append({"id": parts[0], "family": parts[1], "metre": parts[2], "tempo": int(parts[3]), "name": parts[4]})
    rows.sort(key=lambda r: r["id"])
    rng = random.Random(20261203)
    picks = rng.sample(rows, N)
    briefs = []
    for i, p in enumerate(picks, 1):
        tonic = rng.choice(TONICS)
        mode = rng.choice(["major", "minor"])
        tempo = max(40, min(200, round(p["tempo"] * rng.uniform(0.8, 1.2))))
        dur = rng.choice([60, 90, 120, 180])
        prose = (f"{p['name']} instrumental in {tonic} {mode} at {tempo} BPM, {p['metre']} time, "
                 f"about {dur} seconds long.")
        briefs.append({"brief_id": f"B{i:02d}", "preset": p["id"], "tonic": tonic, "mode": mode, "tempo": tempo,
                       "metre": p["metre"], "duration_s": dur, "prose": prose})
    json.dump({"schema": "midigenesis.paper.briefs.v1", "seed": 20261203, "n": N, "briefs": briefs},
              open(sys.argv[2], "w", encoding="utf-8"), indent=1)
    print(f"wrote {N} briefs")
    return 0


if __name__ == "__main__":
    sys.exit(main())
