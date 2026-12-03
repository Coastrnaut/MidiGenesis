"""Shared helpers for paper experiments (research scripts; read projects, never modify product files)."""
import hashlib
import json
import os
import subprocess
import time

PC = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5, "F#": 6, "Gb": 6, "G": 7, "G#": 8, "Ab": 8,
      "A": 9, "A#": 10, "Bb": 10, "B": 11}


def load_project(path):
    text = open(path, encoding="utf-8").read()
    return json.loads(text.split("\n", 1)[1])


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def seconds_at(tick, tempos, ppq):
    """Seconds from tick 0 to `tick` under a tempo map [{tick, microsPerQuarter}] (sorted by tick)."""
    tempos = sorted(tempos, key=lambda t: t["tick"]) or [{"tick": 0, "microsPerQuarter": 500000}]
    secs, prev_tick, mpq = 0.0, 0, tempos[0]["microsPerQuarter"]
    for t in tempos[1:]:
        if t["tick"] >= tick:
            break
        secs += (t["tick"] - prev_tick) / ppq * mpq / 1e6
        prev_tick, mpq = t["tick"], t["microsPerQuarter"]
    return secs + (tick - prev_tick) / ppq * mpq / 1e6


def summary(p):
    """Objective facts of a project: tempo, metre, key, bars, duration in seconds, notes, tracks."""
    tm = p["time"]
    ppq = tm["ppq"]
    tempos = tm["tempos"]
    meter = tm["meters"][0] if tm["meters"] else {"numerator": 4, "denominator": 4}
    bar_ticks = ppq * 4 * meter["numerator"] // meter["denominator"]
    bars = sum(s["bars"] for s in p.get("sections", []))
    end_note = max((n[1] + n[2] for t in p["tracks"] for n in t["notes"]), default=0)
    end_tick = max(bars * bar_ticks, end_note)
    return {
        "tempo_bpm": round(60e6 / tempos[0]["microsPerQuarter"], 2) if tempos else None,
        "tempo_count": len(tempos),
        "metre": f"{meter['numerator']}/{meter['denominator']}",
        "key_tonic_pc": p["key"]["tonic"],
        "key_mode": p["key"]["scale"],
        "bars": bars,
        "duration_s": round(seconds_at(end_tick, tempos, ppq), 3),
        "notes": sum(len(t["notes"]) for t in p["tracks"]),
        "tracks": len(p["tracks"]),
    }


def canonical_events(p):
    """Multiset of note events, independent of ids and track order: (channel, onset, duration, pitch, velocity)."""
    ev = []
    for t in p["tracks"]:
        for n in t["notes"]:
            ev.append((t.get("channel"), n[1], n[2], n[3], n[4]))
    return sorted(ev)


def run(cmd, log, timeout=600):
    """Run a command, append a JSON line to `log` with argv, exit code, wall time and stderr tail."""
    t0 = time.time()
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        rc, err, out = r.returncode, r.stderr[-400:], r.stdout[-400:]
    except subprocess.TimeoutExpired:
        rc, err, out = "timeout", "", ""
    rec = {"argv": [os.path.basename(cmd[0])] + cmd[1:], "rc": rc, "wall_s": round(time.time() - t0, 3),
           "stderr_tail": err, "stdout_tail": out, "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())}
    with open(log, "a", encoding="utf-8") as f:
        f.write(json.dumps(rec) + "\n")
    return rec
