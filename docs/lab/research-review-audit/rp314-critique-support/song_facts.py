"""Facts of one MIDI file, used to check critique statements by hand (RP-314). Standard library only; reads, never writes.

Run from the repository root:  python -I docs/lab/research-review-audit/rp314-critique-support/song_facts.py FILE.mid
Bars are counted from 1 with the time signature of the file (one signature only; more than one is printed as a warning).
"""
import hashlib
import sys
from collections import Counter


def number(data, i):
    value = 0
    while True:
        value = value * 128 + (data[i] & 127)
        i += 1
        if data[i - 1] < 128:
            return value, i


def read(path):
    data = open(path, "rb").read()
    tpq = int.from_bytes(data[12:14], "big")
    tracks, tempos, meters = [], [], []
    i = 14
    while i < len(data):
        size = int.from_bytes(data[i + 4:i + 8], "big")
        i, end = i + 8, i + 8 + size
        time, status, name, notes, on, controls = 0, 0, "", [], {}, Counter()
        while i < end:
            step, i = number(data, i)
            time += step
            if data[i] >= 128:
                status = data[i]
                i += 1
            if status == 255:
                kind = data[i]
                length, i = number(data, i + 1)
                body = data[i:i + length]
                i += length
                if kind == 3:
                    name = body.decode("utf-8", "replace")
                elif kind == 81:
                    tempos.append((time, round(60000000 / int.from_bytes(body, "big"), 2)))
                elif kind == 88:
                    meters.append((time, body[0], 2 ** body[1]))
            elif status in (240, 247):
                length, i = number(data, i)
                i += length
            else:
                kind, channel = status & 240, status & 15
                a = data[i]
                b = data[i + 1] if kind not in (192, 208) else 0
                i += 1 if kind in (192, 208) else 2
                if kind == 144 and b:
                    on.setdefault((channel, a), []).append((time, b))
                elif kind in (128, 144) and on.get((channel, a)):
                    start, velocity = on[(channel, a)].pop(0)
                    notes.append((start, time, a, velocity, channel))
                elif kind == 176:
                    controls[a] += 1
        i = end
        tracks.append((name, sorted(notes), dict(controls)))
    return hashlib.sha256(data).hexdigest(), tpq, tempos, meters, tracks


if __name__ == "__main__":
    sha, tpq, tempos, meters, tracks = read(sys.argv[1])
    print("sha256", sha)
    print("tempo", sorted({t for _, t in tempos}), "changes", len(tempos), "| meter", meters)
    if len({m[1:] for m in meters}) > 1:
        print("WARNING: more than one time signature; bar numbers below are wrong")
    bar = tpq * 4 * meters[0][1] / meters[0][2] if meters else tpq * 4
    print("bars", max(int((n[1] - 1) // bar) + 1 for t in tracks for n in t[1]))
    for name, notes, controls in tracks:
        if notes:
            pitches = [n[2] for n in notes]
            speeds = [n[3] for n in notes]
            per_bar = Counter(int(n[0] // bar) + 1 for n in notes)
            print(f"{name!r} channel {notes[0][4] + 1}: {len(notes)} notes, pitch {min(pitches)}-{max(pitches)}, "
                  f"velocity {min(speeds)}-{max(speeds)} mean {sum(speeds) / len(speeds):.1f}, bars with notes "
                  f"{len(per_bar)}, controls {controls}")
