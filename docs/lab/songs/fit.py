"""Lab helper: melody-chord fit per track of a compiled .mgproj (prototype of an R5-E style metric; lab only).
For each pitched non-drum track: share of note time on chord tones, share on strong beats (beats 1 and 3 in 4/4,
beat 1 otherwise) that are chord tones, share inside the key scale, and the pitch range.
Usage: python -I fit.py SONG.mgproj"""
import json, sys

MODES = {"major": [0, 2, 4, 5, 7, 9, 11], "minor": [0, 2, 3, 5, 7, 8, 10], "dorian": [0, 2, 3, 5, 7, 9, 10],
         "mixolydian": [0, 2, 4, 5, 7, 9, 10], "phrygian": [0, 1, 3, 5, 7, 8, 10], "lydian": [0, 2, 4, 6, 7, 9, 11]}


def load(path):
    return json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])


def main(path):
    p = load(path)
    ppq = p["time"]["ppq"]
    meter = p["time"]["meters"][0] if p["time"].get("meters") else {"numerator": 4, "denominator": 4}
    num = meter.get("numerator", 4) if isinstance(meter, dict) else 4
    bar = ppq * 4 * num // (meter.get("denominator", 4) if isinstance(meter, dict) else 4)
    chords = sorted(p["chords"], key=lambda c: c["start"])
    key = p.get("key", {})
    tonic = key.get("tonic", 0) if isinstance(key, dict) else 0
    mode = key.get("mode", key.get("scale", "major")) if isinstance(key, dict) else "major"
    scale = {(tonic + i) % 12 for i in MODES.get(str(mode).lower(), MODES["major"])}

    def chord_at(t):
        cur = None
        for c in chords:
            if c["start"] <= t < c["start"] + c["duration"]:
                cur = c
        return cur

    out = {}
    for t in p["tracks"]:
        if t.get("role") in ("drums", "percussion") or t.get("channel") == 9 or not t["notes"]:
            continue
        tot = on = sc = 0.0
        strong = strong_on = 0
        lo, hi = 127, 0
        for n in t["notes"]:
            start, dur, pitch = n[1], n[2], n[3]
            lo, hi = min(lo, pitch), max(hi, pitch)
            c = chord_at(start)
            ct = c is not None and pitch % 12 in c["pitchClasses"]
            tot += dur
            on += dur if ct else 0
            sc += dur if pitch % 12 in scale else 0
            pos = start % bar
            if pos == 0 or (num == 4 and pos == 2 * ppq):
                strong += 1
                strong_on += 1 if ct else 0
        out[t["name"]] = {"role": t.get("role"), "notes": len(t["notes"]), "chord_tone_time": round(on / tot, 3),
                          "strong_beat_chord_tones": round(strong_on / strong, 3) if strong else None,
                          "in_scale_time": round(sc / tot, 3), "range": [lo, hi]}
    print(json.dumps(out, indent=1))


if __name__ == "__main__":
    main(sys.argv[1])
