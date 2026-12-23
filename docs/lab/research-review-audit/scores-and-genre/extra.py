"""Looks that were not planned (RP-785). python -I extra.py OUT"""
import json, statistics as st, sys
from pathlib import Path

OUT = Path(sys.argv[1]) / "rc1/offline"
GENRES = ["pop", "rock", "jazz", "folk", "ambient", "house", "hiphop", "chamber"]
load = lambda p: json.loads(p.read_text(encoding="utf-8"))
genre = lambda s: GENRES[(int(s[5:7]) - 1) // 3]

base = OUT / "E59-r2/E-59"
steps = load(base / "steps.json")
print("E59, composite of the songs after import: score, share of the weights that had a value, metrics left out")
for i in sorted(steps["items"], key=lambda i: i["unit"]):
    c = load(base / f"recorded/call-{i['calls']['analyze']:04d}.json")["result"]["composite"]
    print("  %s %-8s %.3f  %.3f  %s" % (i["unit"], genre(i["unit"]), c["score"], c["coverage"], " ".join(c["excluded"])))
rows = [(genre(c["song"]), load(base / f"recorded/call-{c['calls']['analyze']:04d}.json")["result"]["composite"]) for c in steps["controls"] if c["set"] == "random"]
print("random-note controls, score by the genre of their song:")
for g in GENRES:
    v = [c["score"] for h, c in rows if h == g]
    print("  %-8s mean %.3f, from %.3f to %.3f; share of the weights %s" % (g, st.mean(v), min(v), max(v), sorted({round(c["coverage"], 3) for h, c in rows if h == g})))

base = OUT / "E09-r2/E-09"
first = load(base / "steps.json")["seeds"][0]
order = {r["id"][:7]: r for r in load(base / f"recorded/call-{first['rank_call']:04d}.json")["result"]["ranking"]["order"]}
print("E09, fitness composite at the first seed, and how many of its four metrics had a value")
print("  " + ", ".join("%s %s %.3f (%d)" % (s, genre(s), order[s]["score"], order[s]["resolved_objectives"]) for s in sorted(order)))
