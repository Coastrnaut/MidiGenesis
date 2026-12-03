"""MG-616 evidence helper: compile every corpus song at its manifest seed with the Release CLI, read the gate from
`midigenesis analyze`, and measure each melody track (lead role, plus theme tracks in other roles) per track and per
section: range, distinct pitches, stepwise ratio, interval entropy (same definitions as docs/lab/songs2/melody.py) and
strong-beat chord-tone share (same definition as docs/lab/songs/fit.py: beats 1 and 3 in 4/4, beat 1 otherwise).
Usage: python -I measure.py CLI_EXE CORPUS_DIR OUT_DIR [SONG.mgl ...]   (prints JSON)"""
import hashlib, json, math, os, subprocess, sys
from collections import Counter


def proj(path):
    return json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])


def line_metrics(notes):
    top = {}
    for n in notes:
        if n[1] not in top or n[3] > top[n[1]]:
            top[n[1]] = n[3]
    line = [top[k] for k in sorted(top)]
    if len(line) < 2:
        return {"notes": len(line)}
    iv = [b - a for a, b in zip(line, line[1:])]
    nz = [x for x in iv if x]
    h = Counter(min(12, abs(x)) for x in iv)
    ent = -sum(c / len(iv) * math.log2(c / len(iv)) for c in h.values()) / math.log2(13)
    return {"notes": len(line), "range": [min(line), max(line)], "span": max(line) - min(line),
            "distinct": len(set(line)), "stepwise": round(sum(1 for x in nz if abs(x) <= 2) / max(1, len(nz)), 3),
            "interval_entropy": round(ent, 3)}


def main(cli, corpus, out, only):
    man = json.load(open(os.path.join(corpus, "corpus.json"), encoding="utf-8"))
    os.makedirs(out, exist_ok=True)
    res = {}
    for e in man["entries"]:
        if e["kind"] != "song":
            continue
        name = os.path.basename(e["file"])[:-4]
        if only and name not in only:
            continue
        mid, pj = os.path.join(out, name + ".mid"), os.path.join(out, name + ".mgproj")
        c = subprocess.run([cli, "mgl", "compile", os.path.join(corpus, e["file"]), "--seed", str(e["seed"]), "--out", mid,
                            "--project", pj], capture_output=True, text=True)
        if c.returncode != 0:
            res[name] = {"compile_error": (c.stdout + c.stderr).strip()[-400:]}
            continue
        a = json.loads(subprocess.run([cli, "analyze", pj], capture_output=True, text=True).stdout)
        p = proj(pj)
        ppq = p["time"]["ppq"]
        m = p["time"]["meters"][0] if p["time"].get("meters") else {"numerator": 4, "denominator": 4}
        num, den = m.get("numerator", 4), m.get("denominator", 4)
        bar = ppq * 4 * num // den
        chords = sorted(p["chords"], key=lambda c: c["start"])
        secs = sorted(p.get("sections", []), key=lambda s: s.get("startBar", 0))

        def chord_at(t):
            cur = None
            for ch in chords:
                if ch["start"] <= t < ch["start"] + ch["duration"]:
                    cur = ch
            return cur

        def sec_at(t):
            cur = "?"
            for s in secs:
                if s.get("startBar", 0) * bar <= t:
                    cur = s.get("label", "?")
            return cur

        tracks = {}
        for t in p["tracks"]:
            if t.get("role") in ("drums", "percussion") or not t["notes"]:
                continue
            strong = strong_on = 0
            for n in t["notes"]:
                if n[1] % bar == 0 or (num == 4 and den == 4 and n[1] % bar == 2 * ppq):
                    strong += 1
                    ch = chord_at(n[1])
                    strong_on += 1 if ch is not None and n[3] % 12 in ch["pitchClasses"] else 0
            info = {"role": t.get("role"), **line_metrics(t["notes"]),
                    "strong_beat_chord_tones": round(strong_on / strong, 3) if strong else None}
            by = {}
            for n in t["notes"]:
                by.setdefault(sec_at(n[1]), []).append(n)
            info["sections"] = {k: line_metrics(v) for k, v in by.items()}
            tracks[t["name"]] = info
        res[name] = {"gate": a.get("hardGatePassed"), "midi_sha256": hashlib.sha256(open(mid, "rb").read()).hexdigest(),
                     "pinned": e["midi_sha256"], "tracks": tracks}
    print(json.dumps(res, indent=1))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], sys.argv[3], set(sys.argv[4:]))
