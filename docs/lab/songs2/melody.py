"""Lab helper: song-level melody metrics over ALL melody tracks merged (lab prototype; product analysis reads only the
first Lead-role track, see NOTES.md). Mirrors src/analysis/analysis.cpp: top note per onset, intervals between
consecutive onsets, stepwise = |i| in 1..2 of nonzero moves, interval entropy over min(12,|i|) / log2(13),
range usage = (hi-lo)/24, motif recurrence = share of interval 4-grams that recur.
Usage: python -I melody.py SONG.mgproj TRACK [TRACK ...]   (prints JSON)"""
import json, math, sys
from collections import Counter


def metrics(path, names):
    p = json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])
    top = {}
    for t in p["tracks"]:
        if t["name"] in names:
            for n in t["notes"]:
                if n[1] not in top or n[3] > top[n[1]]:
                    top[n[1]] = n[3]
    line = [top[k] for k in sorted(top)]
    iv = [b - a for a, b in zip(line, line[1:])]
    if len(iv) < 4:
        return None
    nz = [x for x in iv if x]
    h = Counter(min(12, abs(x)) for x in iv)
    ent = -sum(c / len(iv) * math.log2(c / len(iv)) for c in h.values()) / math.log2(13)
    grams = Counter(tuple(iv[i:i + 4]) for i in range(len(iv) - 3))
    tot = sum(grams.values())
    return {"notes": len(line), "stepwise": round(sum(1 for x in nz if abs(x) <= 2) / max(1, len(nz)), 3),
            "interval_entropy": round(ent, 3), "range_usage": round((max(line) - min(line)) / 24, 3),
            "motif_recurrence": round(sum(c for c in grams.values() if c > 1) / tot, 3) if tot else 0.0}


if __name__ == "__main__":
    print(json.dumps(metrics(sys.argv[1], set(sys.argv[2:]))))
