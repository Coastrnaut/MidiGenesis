"""Per-song before/after table of the MG-616 corpus repair from before.json and after.json (measure.py output).
Usage: python -I table.py BEFORE.json AFTER.json   (prints Markdown)"""
import json, sys
b, a = (json.load(open(p, encoding="utf-8")) for p in sys.argv[1:3])
print("| song | gate before -> after | lead track | span before -> after (MIDI) | stepwise | interval entropy | strong-beat chord tones |")
print("|---|---|---|---|---|---|---|")
for s in a:
    for t, x in a[s]["tracks"].items():
        if x["role"] != "lead":
            continue
        y = b[s]["tracks"][t]
        f = lambda k: f"{y.get(k)} -> {x.get(k)}"
        print(f"| {s} | {b[s]['gate']} -> {a[s]['gate']} | {t} | {y['span']} ({y['range'][0]}..{y['range'][1]}) -> {x['span']} ({x['range'][0]}..{x['range'][1]}) "
              f"| {f('stepwise')} | {f('interval_entropy')} | {f('strong_beat_chord_tones')} |")
