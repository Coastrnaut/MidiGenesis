"""Lab helper: which track pairs cause arrangement.register_collisions (notes overlapping in time within 2 semitones
of a note on another pitched track). Prints, per pair, how many notes of the first track collide with the second.
Usage: python -I collide.py SONG.mgproj"""
import json, sys
from collections import Counter


def main(path):
    p = json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])
    tracks = [t for t in p["tracks"] if t.get("role") not in ("drums", "percussion") and t.get("channel") != 9 and t["notes"]]
    total = sum(len(t["notes"]) for t in tracks)
    pairs, involved = Counter(), 0
    for a in tracks:
        for n in a["notes"]:
            s, e, pitch = n[1], n[1] + n[2], n[3]
            hit = False
            for b in tracks:
                if b is a:
                    continue
                if any(m[1] < e and s < m[1] + m[2] and abs(m[3] - pitch) <= 2 for m in b["notes"]):
                    pairs[(a["name"], b["name"])] += 1
                    hit = True
            involved += hit
    print(f"{involved}/{total} notes collide ({involved / max(1, total):.2f})")
    for (x, y), c in pairs.most_common(8):
        print(f"  {x:>12s} vs {y:<12s} {c}")


if __name__ == "__main__":
    main(sys.argv[1])
