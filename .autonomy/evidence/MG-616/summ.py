"""Print a compact summary of a measure.py JSON file. Usage: python -I summ.py FILE.json"""
import json, sys
d = json.load(open(sys.argv[1], encoding="utf-8"))
for s, v in d.items():
    if "compile_error" in v:
        print(s, v); continue
    print(s, "gate", v["gate"], "pin_matches", v["midi_sha256"] == v["pinned"])
    for t, i in v["tracks"].items():
        print("   ", t, i["role"], i.get("range"), "span", i.get("span"), "distinct", i.get("distinct"), "step", i.get("stepwise"),
              "ent", i.get("interval_entropy"), "sbct", i["strong_beat_chord_tones"])
        if i["role"] == "lead":
            for sec, m in i["sections"].items():
                print("        ", sec, m.get("range"), "d", m.get("distinct"), "st", m.get("stepwise"), "en", m.get("interval_entropy"))
