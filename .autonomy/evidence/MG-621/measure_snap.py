"""MG-621 lab measurement (offline, symbolic metrics only; nobody listened to these outputs).

For each of the five chord-blind lead engines, compiles the four docs/lab/songs/*_E.mgl plans with only the lead track
changed (ENGINE <engine>; PARAM chord_snap = <0|1>; the plan's own REGISTER; DENSITY 1), seeds 1-3, and measures the
lead's strong-beat chord tones (docs/lab/songs/fit.py, the research reference) and melody.motif_recurrence,
melody.stepwise_ratio and melody.interval_entropy (`midigenesis analyze`). Also compiles the 3/4 folk song with
`ENGINE search_cadence_target; PARAM phrase_bars = 3` (seeds 1-3) and probes fractional integer values.

Usage: python -I measure_snap.py [BUILD_DIR]   (default: <repo>/build/windows-msvc/Release)
Writes <repo>/out/mg621-measure/ (gitignored) and prints a table. At most 4 helper processes at once."""
import concurrent.futures as cf
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
BUILD = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build", "windows-msvc", "Release")
EXE = os.path.join(BUILD, "midigenesis.exe")
FIT = os.path.join(ROOT, "docs", "lab", "songs", "fit.py")
SONGS_DIR = os.path.join(ROOT, "docs", "lab", "songs")
OUT = os.path.join(ROOT, "out", "mg621-measure")
SONGS = ["folk_hill_road", "lofi_window_seat", "pop_paper_planes", "synthwave_night_drive"]
ENGINES = ["antecedent_consequent", "motif_interpolation", "motif_interval_contraction", "motif_sequence_up", "phrase_sentence"]
SEEDS = [1, 2, 3]
# Engine parameters of the acceptance rows: defaults, except the two engines whose repeated material drifts against the
# bar lines (their default rows are reported too). From a sweep of length 3..8 / unit_bars 1..4 with chord_snap 0/1.
ACCEPT = {"motif_sequence_up": {"length": 3}, "phrase_sentence": {"unit_bars": 4}}
METRICS = ["melody.motif_recurrence", "melody.stepwise_ratio", "melody.interval_entropy"]


def run(args, timeout=180):
    try:
        return subprocess.run(args, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return subprocess.CompletedProcess(args, 124, "", "timeout")


def lead_line(text):
    for line in text.splitlines():
        if line.startswith("TRACK ") and "ROLE LEAD" in line:
            return line
    raise ValueError("no lead track")


def make_plan(song, engine, params):
    text = open(os.path.join(SONGS_DIR, f"{song}_E.mgl"), encoding="utf-8").read()
    old = lead_line(text)
    new = re.sub(r"ENGINE \w+;", f"ENGINE {engine};", old)
    new = re.sub(r" PARAM \w+ = [^;]+;", "", new)
    new = re.sub(r" DENSITY [^;]+;", "", new)
    extra = "".join(f" PARAM {k} = {v};" for k, v in params.items())
    new = new.replace("ROLE LEAD;", "ROLE LEAD;" + extra, 1)
    return text.replace(old, new)


def one(job):
    song, engine, params, seed = job
    tag = engine + "".join(f"_{k}{v}" for k, v in params.items())
    d = os.path.join(OUT, tag)
    os.makedirs(d, exist_ok=True)
    base = os.path.join(d, f"{song}_s{seed}")
    open(base + ".mgl", "w", newline="\n", encoding="utf-8").write(make_plan(song, engine, params))
    rec = {"song": song, "engine": engine, "params": params, "seed": seed, "error": None}
    c = run([EXE, "mgl", "compile", base + ".mgl", "--seed", str(seed), "--out", base + ".mid", "--project", base + ".mgproj"])
    if c.returncode or not os.path.exists(base + ".mgproj"):
        rec["error"] = (c.stderr.strip() or c.stdout.strip())[-300:] or f"rc={c.returncode}"
        return rec
    a = run([EXE, "analyze", base + ".mgproj"])
    try:
        m = json.loads(a.stdout)["metrics"]
        rec.update({k: m[k].get("value") for k in METRICS if k in m})
    except (ValueError, KeyError) as e:
        rec["error"] = f"analyze: {e}"
        return rec
    f = run([sys.executable, "-I", FIT, base + ".mgproj"])
    leads = [x for x in json.loads(f.stdout).values() if x["role"] == "lead"]
    sl = [x for x in leads if x["strong_beat_chord_tones"] is not None]
    rec["strong_ct"] = sum(x["strong_beat_chord_tones"] * x["notes"] for x in sl) / sum(x["notes"] for x in sl) if sl else None
    return rec


def mean(xs):
    xs = [x for x in xs if x is not None]
    return sum(xs) / len(xs) if xs else None


def probes():
    res = []
    d = os.path.join(OUT, "probes")
    os.makedirs(d, exist_ok=True)
    for engine, params in [("motif_interval_contraction", {"length": "4.5"}), ("phrase_sentence", {"unit_bars": "1.5"}),
                           ("search_cadence_target", {"phrase_bars": "2.5"}), ("motif_sequence_up", {"chord_snap": "0.5"}),
                           ("contour_arch", {"span": "6.5"})]:
        path = os.path.join(d, f"{engine}.mgl")
        open(path, "w", newline="\n", encoding="utf-8").write(make_plan("pop_paper_planes", engine, params))
        v = run([EXE, "mgl", "validate", path])
        msg = (v.stderr.strip() or v.stdout.strip()).splitlines()
        res.append({"engine": engine, "params": params, "validate_rc": v.returncode,
                    "refused": "mgl.sem.param_integer" in (v.stderr + v.stdout), "message": msg[0][-200:] if msg else ""})
    return res


def main():
    os.makedirs(OUT, exist_ok=True)
    configs = [(e, {}) for e in ENGINES] + [(e, p) for e, p in ACCEPT.items()]
    jobs = [(s, e, dict(p, chord_snap=snap), seed) for e, p in configs for snap in (0, 1) for s in SONGS for seed in SEEDS]
    jobs += [("folk_hill_road", "search_cadence_target", {"phrase_bars": 3}, seed) for seed in SEEDS]
    with cf.ThreadPoolExecutor(max_workers=4) as ex:
        recs = list(ex.map(one, jobs))
    open(os.path.join(OUT, "runs.jsonl"), "w", encoding="utf-8").write("".join(json.dumps(r) + "\n" for r in recs))
    print(f"binary: {EXE}")
    print("| engine | params | chord_snap | runs | errors | strong CT (mean) | strong CT (min song) | motif rec. | stepwise | int. entropy | meets 0.85/0.7 |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    verdict = True
    for e, p in configs:
        for snap in (0, 1):
            rs = [r for r in recs if r["engine"] == e and r["params"] == dict(p, chord_snap=snap)]
            ok = [r for r in rs if not r["error"]]
            ct, rec = mean([r.get("strong_ct") for r in ok]), mean([r.get("melody.motif_recurrence") for r in ok])
            per_song = [mean([r.get("strong_ct") for r in ok if r["song"] == s]) for s in SONGS]
            meets = len(ok) == len(rs) and ct is not None and rec is not None and ct >= 0.85 and rec >= 0.7
            if snap == 1 and (p or e not in ACCEPT):
                verdict &= meets
            f = lambda x: "-" if x is None else f"{x:.3f}"
            ptxt = ", ".join(f"{k} {v}" for k, v in p.items()) or "defaults"
            print(f"| {e} | {ptxt} | {snap} | {len(rs)} | {len(rs) - len(ok)} | {f(ct)} | {f(min((x for x in per_song if x is not None), default=None))} | "
                  f"{f(rec)} | {f(mean([r.get('melody.stepwise_ratio') for r in ok]))} | "
                  f"{f(mean([r.get('melody.interval_entropy') for r in ok]))} | {'yes' if meets else 'no'} |")
    folk = [r for r in recs if r["engine"] == "search_cadence_target"]
    folk_err = [r for r in folk if r["error"]]
    print(f"\nfolk 3/4 search_cadence_target phrase_bars 3: {len(folk) - len(folk_err)} of {len(folk)} compiled"
          + (f"; first error: {folk_err[0]['error']}" if folk_err else ""))
    pr = probes()
    print(f"fractional integer probes refused: {sum(p['refused'] for p in pr)} of {len(pr)}")
    for p in pr:
        print(f"  {p['engine']} {p['params']}: rc={p['validate_rc']} {p['message']}")
    print(f"\nverdict (acceptance rows: defaults, or the ACCEPT parameters): snap acceptance {'met' if verdict else 'NOT met'}; 3/4 fix {'met' if not folk_err else 'NOT met'}")


if __name__ == "__main__":
    main()
