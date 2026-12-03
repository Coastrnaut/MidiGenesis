"""MG-623 oracle: the product's melody-chord fit against the research lab prototype docs/lab/songs/fit.py.

Compiles every docs/lab/songs/*.mgl (read-only) with `midigenesis mgl compile --seed 1 --project` into WORK, runs
fit.py (read-only, python -I) and `midigenesis analyze` on each project and asserts, for every pitched non-drum track,
chord-tone time, strong-beat chord tones and in-scale time within 0.02 of fit.py and the same range. For songs with a
single melody track the song-level song.melody_* values must match that track's fit.py values within 0.02; for songs
with several melody tracks the difference to fit.py's note-weighted mean (the aggregation of docs/lab/songs/TRIAL.md)
is logged only, because fit.py reports no pooled value. Finally a 160-bar probe (`generate --prompt "lofi hip hop"
--seed 1`) is analysed from its .mid (no sections) and song.section_contrast must be known with confidence > 0.
Usage: song_fit_oracle.py --cli MIDIGENESIS --lab docs/lab/songs --work DIR ; prints "song_fit_oracle: OK".
"""
import argparse
import glob
import json
import os
import subprocess
import sys

TOL = 0.02


def run(args):
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"FAILED ({r.returncode}): {' '.join(args)}\n{r.stdout[-2000:]}\n{r.stderr[-2000:]}")
    return r.stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cli", required=True)
    ap.add_argument("--lab", required=True)
    ap.add_argument("--work", required=True)
    a = ap.parse_args()
    os.makedirs(a.work, exist_ok=True)
    fit_py = os.path.join(a.lab, "fit.py")
    songs = sorted(glob.glob(os.path.join(a.lab, "*.mgl")))
    if len(songs) < 8:
        raise SystemExit(f"expected the eight lab songs in {a.lab}, found {len(songs)}")
    failures = []
    worst = 0.0
    compared = 0
    for mgl in songs:
        name = os.path.splitext(os.path.basename(mgl))[0]
        mid, proj = os.path.join(a.work, name + ".mid"), os.path.join(a.work, name + ".mgproj")
        run([a.cli, "mgl", "compile", mgl, "--seed", "1", "--out", mid, "--project", proj])
        ref = json.loads(run([sys.executable, "-I", fit_py, proj]))
        got = json.loads(run([a.cli, "analyze", proj]))
        per = {t["track"]: t for t in got["melodyChordFit"]}
        if set(per) != set(ref):
            failures.append(f"{name}: track sets differ product={sorted(per)} fit.py={sorted(ref)}")
            continue
        for track, r in ref.items():
            p = per[track]
            for key in ("chord_tone_time", "strong_beat_chord_tones", "in_scale_time"):
                rv, pv = r[key], p[key]
                if (rv is None) != (pv is None):
                    failures.append(f"{name}/{track}/{key}: fit.py={rv} product={pv}")
                    continue
                if rv is None:
                    continue
                d = abs(rv - pv)
                worst = max(worst, d)
                compared += 1
                print(f"{name:26s} {track:12s} {key:24s} fit.py={rv:.3f} product={pv:.6f} delta={d:.4f}")
                if d > TOL:
                    failures.append(f"{name}/{track}/{key}: |{pv:.6f} - {rv}| = {d:.4f} > {TOL}")
            if list(r["range"]) != list(p["range"]) or r["notes"] != p["notes"] or r["role"] != p["role"]:
                failures.append(f"{name}/{track}: range/notes/role fit.py={r['range']},{r['notes']},{r['role']} product={p['range']},{p['notes']},{p['role']}")
        melody = got["melodySource"]["tracks"]
        sm = got["songMetrics"]
        pairs = [("song.melody_chord_tone_time", "chord_tone_time"), ("song.melody_strong_beat_chord_tones", "strong_beat_chord_tones"),
                 ("song.melody_in_scale_time", "in_scale_time")]
        for mid_id, key in pairs:
            m = sm[mid_id]
            if len(melody) == 1 and ref[melody[0]][key] is None:
                if not m["unknown"]:
                    failures.append(f"{name}/{mid_id}: fit.py has no value but the product reports {m['value']}")
            elif len(melody) == 1:
                rv = ref[melody[0]][key]
                d = abs(rv - m["value"])
                worst = max(worst, d)
                compared += 1
                print(f"{name:26s} {'(song)':12s} {mid_id:36s} fit.py[{melody[0]}]={rv:.3f} product={m['value']:.6f} delta={d:.4f}")
                if m["unknown"] or d > TOL:
                    failures.append(f"{name}/{mid_id}: product={m['value']} unknown={m['unknown']} fit.py={rv}")
            else:
                vals = [(ref[t][key], ref[t]["notes"]) for t in melody if ref[t][key] is not None]
                w = sum(v * n for v, n in vals) / max(1, sum(n for _, n in vals))
                print(f"{name:26s} {'(song)':12s} {mid_id:36s} product={m['value']:.6f} fit.py note-weighted mean={w:.3f} "
                      f"delta={abs(w - m['value']):.4f} (logged only: {len(melody)} melody tracks)")
        for sid in ("song.hook_recurrence", "song.hook_distinctiveness", "song.melody_fit_section_min", "song.section_contrast", "song.energy_curve_fit"):
            m = sm[sid]
            print(f"{name:26s} {'(song)':12s} {sid:36s} value={m['value']:.4f} confidence={m['confidence']:.3f} unknown={m['unknown']} {m['explanation']}")
    # 160-bar probe without sections
    pmid, pproj = os.path.join(a.work, "probe.mid"), os.path.join(a.work, "probe.mgproj")
    out = run([a.cli, "generate", "--prompt", "lofi hip hop", "--seed", "1", "--out", pmid, "--project", pproj])
    print(out.strip())
    for path in (pmid, pproj):
        got = json.loads(run([a.cli, "analyze", path]))
        base = got["metrics"]["arrangement.section_contrast"]
        m = got["songMetrics"]["song.section_contrast"]
        print(f"probe {os.path.basename(path):14s} arrangement.section_contrast confidence={base['confidence']:.3f} unknown={base['unknown']} | "
              f"song.section_contrast value={m['value']:.4f} confidence={m['confidence']:.3f} unknown={m['unknown']} ({m['explanation']})")
        if m["unknown"] or not m["confidence"] > 0:
            failures.append(f"probe {path}: song.section_contrast confidence {m['confidence']} unknown={m['unknown']}")
    print(f"compared values: {compared}, worst delta: {worst:.4f}, tolerance: {TOL}")
    if failures:
        print("\n".join(failures))
        raise SystemExit(f"{len(failures)} failures")
    print("song_fit_oracle: OK")


if __name__ == "__main__":
    main()
