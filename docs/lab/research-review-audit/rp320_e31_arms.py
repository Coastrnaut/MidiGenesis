"""RP-320: compare the three arms of the recorded E31 run from its saved command replies. Reads only, changes nothing.
Run: python -I rp320_e31_arms.py <folder E31-r2/E-31>"""
import json
import re
import sys
from collections import Counter
from pathlib import Path

run = Path(sys.argv[1])
songs, albums, duplicates, relations, seed_flags = {}, {}, {}, {}, Counter()
for line in (run / "recorded/index.jsonl").read_text(encoding="utf-8").splitlines():
    entry = json.loads(line)
    argv = entry["argv"]
    album, seed, arm = re.match(r"ws-(album-\d+)-(\d+)-(\w)", argv[argv.index("--project") + 1]).groups()
    if "add-track" in argv:
        seed_flags["--seed" in argv or "--compile-seed" in argv] += 1
    if argv[2] != "export" and argv[3] not in ("album", "duplicates", "relations"):
        continue
    result = json.loads((run / entry["path"]).read_text(encoding="utf-8"))["result"]
    if argv[2] == "export":
        track = re.search(r"(?:run-1/|album-)t(\d+)", argv[argv.index("--branch") + 1]).group(1)
        songs[album, seed, arm, track] = (result["revision"]["score_hash"], result["files"][0]["sha256"])
    else:
        {"album": albums, "duplicates": duplicates, "relations": relations}[argv[3]][album, seed, arm] = result

print("songs", len(songs), "album cells", len(albums), "add-track calls with a seed option", dict(seed_flags))
for x, y in ("BC", "AB"):
    pairs = [(h, songs[a, s, y, t]) for (a, s, r, t), h in songs.items() if r == x]
    print(f"{x} = {y}: score", sum(p[0] == q[0] for p, q in pairs), "MIDI file", sum(p[1] == q[1] for p, q in pairs), "of", len(pairs))
for arm in "ABC":
    versions = {}
    for (a, s, r, t), h in songs.items():
        if r == arm:
            versions.setdefault((a, t), set()).add(h[1])
    print(arm, "different MIDI files over the 3 seeds:", dict(Counter(len(v) for v in versions.values())))
print("declared (key, tempo) relations:", dict(Counter((k[2], p["key"]["declared"], p["tempo"]["declared"]["relation"])
                                                       for k, r in relations.items() for p in r["pairs"])))
for arm in "BC":
    pairs = [p for k, r in duplicates.items() if k[2] == arm for p in r["report"]["pairs"]]
    print(arm, "pairs flagged", sum(p["verdict"] != "clear" for p in pairs), "of", len(pairs))
for name, which in (("first", 0), ("last", -1)):
    items = [i for r in albums.values() for i in r["checks"][which]["items"].items()]
    print(f"A {name} check:", dict(Counter(k.split(":")[0] for k, _ in items)), "failed", sum(not ok for _, ok in items))
print("A repairs:", dict(Counter(("accepted" if q["accepted"] else "refused") for r in albums.values() for q in r["repairs"])),
      "outcomes:", dict(Counter(r["outcome"] for r in albums.values())))
