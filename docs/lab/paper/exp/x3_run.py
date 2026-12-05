"""Paper experiment X3 (parameter control), as preregistered.

Strategies = every strategy whose `catalog` lists a parameter named exactly `density` (primary) and, as declared in
deviations.md, `energy` (exploratory secondary, because no strategy exposes a parameter named `velocity`).
For each: `preview ID --param P=L --seed s --bars 8 --out F.mid` at L in {0.2,0.4,0.6,0.8}, seeds 1..3.
Measures from the MIDI file: note-ons per bar and mean velocity.
Every preview song is also kept in out/experiments/paper-x3/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py).

usage: python -I x3_run.py EXE OUTDIR
"""
import json
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))  # docs/lab: keep_songs
from common import run, sha256  # noqa: E402
from stats import spearman, wilson  # noqa: E402
from keep_songs import Songs, command_of  # noqa: E402

LEVELS = [0.2, 0.4, 0.6, 0.8]
SEEDS = [1, 2, 3]
BARS = 8


def midi_notes(path):
    """(count of note-on events with velocity > 0, list of velocities) from a Standard MIDI File."""
    data = open(path, "rb").read()
    pos, vels = 14, []
    while pos + 8 <= len(data):
        tag, ln = data[pos:pos + 4], struct.unpack(">I", data[pos + 4:pos + 8])[0]
        pos += 8
        if tag == b"MTrk":
            i, end, status = pos, pos + ln, 0
            while i < end:
                while data[i] & 0x80:  # delta-time varint
                    i += 1
                i += 1
                b = data[i]
                if b == 0xFF:
                    i += 2
                    n, shift = 0, 0
                    ln2 = 0
                    while True:
                        c = data[i]
                        ln2 = (ln2 << 7) | (c & 0x7F)
                        i += 1
                        if not c & 0x80:
                            break
                    i += ln2
                    continue
                if b in (0xF0, 0xF7):
                    i += 1
                    ln2 = 0
                    while True:
                        c = data[i]
                        ln2 = (ln2 << 7) | (c & 0x7F)
                        i += 1
                        if not c & 0x80:
                            break
                    i += ln2
                    continue
                if b & 0x80:
                    status = b
                    i += 1
                kind = status & 0xF0
                if kind in (0xC0, 0xD0):
                    i += 1
                else:
                    if kind == 0x90 and data[i + 1] > 0:
                        vels.append(data[i + 1])
                    i += 2
        pos += ln
    return len(vels), vels


def main() -> int:
    exe, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    os.makedirs(os.path.join(out, "x3"), exist_ok=True)
    log = os.path.join(out, "attempts_x3.jsonl")
    songs = Songs("paper-x3")
    ids = [l.split("\t")[0] for l in subprocess.run([exe, "strategies"], capture_output=True, text=True).stdout.splitlines()
           if "\t" in l]
    targets = []
    for i in ids:
        cat = subprocess.run([exe, "catalog", i], capture_output=True, text=True).stdout
        for m in re.finditer(r"^param=(\w+) min=(\S+) max=(\S+) default=(\S+)", cat, re.M):
            if m.group(1) in ("density", "energy"):
                targets.append({"strategy": i, "param": m.group(1), "min": float(m.group(2)), "max": float(m.group(3))})
    rows = []
    for t in targets:
        xs, dens, vel = [], [], []
        fails = 0
        for lvl in LEVELS:
            value = t["min"] + lvl * (t["max"] - t["min"])
            for s in SEEDS:
                f = os.path.join(out, "x3", f"{t['strategy']}_{t['param']}_{lvl}_s{s}.mid")
                cmd = [exe, "preview", t["strategy"], "--param", f"{t['param']}={value:g}", "--seed", str(s),
                       "--bars", str(BARS), "--out", f]
                rec = run(cmd, log)
                if rec["rc"] != 0 or not os.path.exists(f):
                    fails += 1
                    continue
                songs.keep(f, t["param"], f"{t['strategy']}_{lvl}", s, command=command_of(cmd))
                n, vs = midi_notes(f)
                xs.append(lvl)
                dens.append(n / BARS)
                vel.append(sum(vs) / len(vs) if vs else 0.0)
        rows.append({**t, "runs": len(xs), "failed": fails, "rho_notes_per_bar": spearman(xs, dens),
                     "rho_mean_velocity": spearman(xs, vel),
                     "notes_per_bar_by_level": {str(l): [d for x, d in zip(xs, dens) if x == l] for l in LEVELS},
                     "velocity_by_level": {str(l): [round(v, 2) for x, v in zip(xs, vel) if x == l] for l in LEVELS}})
    summary = {}
    for p, measure in (("density", "rho_notes_per_bar"), ("energy", "rho_notes_per_bar"), ("energy", "rho_mean_velocity")):
        rs = [r for r in rows if r["param"] == p]
        defined = [r for r in rs if r[measure] == r[measure]]
        k = sum(1 for r in defined if r[measure] >= 0.8)
        summary[f"{p}:{measure}"] = {"strategies": len(rs), "rho_defined": len(defined), "rho_ge_0.8": k,
                                     "wilson_over_all": wilson(k, len(rs)),
                                     "no_change": [r["strategy"] for r in rs if r[measure] != r[measure]]}
    json.dump({"rows": rows, "summary": summary}, open(os.path.join(out, "x3_results.json"), "w"), indent=1)
    print(json.dumps(summary, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
