"""Lab: parameter sweep of lead (melody) engines inside the four E songs of docs/lab/songs (lab only, offline).

For each engine below, reads its declared parameters from `midigenesis catalog ID`, sweeps every integer value of
those parameters (the declared ranges are small), crossed with two track-level knobs every engine accepts
(DENSITY thinning and the REGISTER window), in a copy of each *_E.mgl whose lead track gets the engine, seeds 1-3.
Measures per run: lead strong-beat chord tones and chord-tone time (docs/lab/songs/fit.py), melody.stepwise_ratio,
melody.interval_entropy, melody.motif_recurrence, melody.range_usage, arrangement.register_collisions (analyze),
plus generation/validation errors. Also probes out-of-range, fractional and unknown parameter values.
Metric results only: nobody listened to these outputs.

Usage: python -I sweep.py [OUT_DIR] [--summarize-only]   (default C:/GIT/MidiGenesis/out/params-2026-12-02)
Writes OUT_DIR/runs.jsonl (one line per run), OUT_DIR/probes.json, OUT_DIR/summary.json and prints a table.
At most 4 helper processes run at once. Every compiled song is also kept in
out/experiments/params-sweep/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py)."""
import concurrent.futures as cf
import itertools
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
EXE = os.path.join(ROOT, "build", "windows-msvc", "Release", "midigenesis.exe")
sys.path.insert(0, os.path.join(ROOT, "docs", "lab"))
from keep_songs import Songs, command_of  # noqa: E402
SONGS_KEPT = None  # set in main(): this run's kept songs
FIT = os.path.join(ROOT, "docs", "lab", "songs", "fit.py")
SONGS_DIR = os.path.join(ROOT, "docs", "lab", "songs")
SONGS = ["folk_hill_road", "lofi_window_seat", "pop_paper_planes", "synthwave_night_drive"]
SEEDS = [1, 2, 3]
ENGINES = ["antecedent_consequent", "motif_interpolation", "motif_interval_contraction", "motif_sequence_up",
           "phrase_sentence", "search_cadence_target", "chord_tone_weighted"]
REFERENCE = ["contour_arch"]  # chord-snapping reference engine (not in scope; shown for comparison only)
DENSITIES = [1.0, 0.75, 0.5]
REGISTERS = ["song", "narrow", "high"]  # song = the E plan's REGISTER (two octaves); see register_for()
METRICS = ["melody.stepwise_ratio", "melody.interval_entropy", "melody.motif_recurrence", "melody.range_usage",
           "arrangement.register_collisions"]
NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
WORKERS = 4


def run(args, timeout=120):
    try:
        return subprocess.run(args, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return subprocess.CompletedProcess(args, 124, "", "timeout")


def pname(m):
    return f"{NAMES[m % 12]}{m // 12 - 1}"


def pnum(s):
    m = re.fullmatch(r"([A-G])(#|b)?(-?\d)", s)
    v = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[m.group(1)] + {"#": 1, "b": -1, None: 0}[m.group(2)]
    return v + 12 * (int(m.group(3)) + 1)


def catalog_params(engine):
    out = run([EXE, "catalog", engine]).stdout
    ps = {}
    for line in out.splitlines():
        m = re.match(r"param=(\w+) min=(\S+) max=(\S+) default=(\S+)", line)
        if m:
            ps[m.group(1)] = tuple(float(x) for x in m.groups()[1:])
    return ps


def grid(params, engine):
    """Every integer value for integer-valued params; a few points for real-valued ones."""
    axes = []
    for name, (lo, hi, _d) in params.items():
        if engine in REFERENCE and name == "density":
            vals = [2.0]  # notes per beat of the reference; keep its default
        elif lo == int(lo) and hi == int(hi) and hi - lo <= 8 and name != "rest":
            vals = [float(v) for v in range(int(lo), int(hi) + 1)]
        else:
            vals = sorted({lo, (lo + hi) / 2, hi})
        axes.append([(name, v) for v in vals])
    return [dict(c) for c in itertools.product(*axes)] if axes else [{}]


def lead_line(text):
    for line in text.splitlines():
        if line.startswith("TRACK ") and "ROLE LEAD" in line:
            return line
    raise ValueError("no lead track")


def register_for(song_line, kind):
    lo, hi = (pnum(x) for x in re.search(r"REGISTER (\S+)\.\.(\S+);", song_line).groups())
    if kind == "narrow":
        lo, hi = lo + 5, lo + 17          # one octave a fourth above the plan's floor
    elif kind == "high":
        lo, hi = lo + 7, hi + 7           # same two-octave span, a fifth higher
    return f"{pname(lo)}..{pname(hi)}"


def make_plan(song, engine, params, density, reg):
    text = open(os.path.join(SONGS_DIR, f"{song}_E.mgl"), encoding="utf-8").read()
    old = lead_line(text)
    new = re.sub(r"ENGINE \w+;", f"ENGINE {engine};", old)
    new = re.sub(r"REGISTER \S+;", f"REGISTER {register_for(old, reg)};", new)
    extra = "".join(f" PARAM {k} = {fmt(v)};" for k, v in params.items())
    if density < 1.0:
        extra += f" DENSITY {fmt(density)};"
    new = new.replace("ROLE LEAD;", "ROLE LEAD;" + extra, 1)
    return text.replace(old, new)


def fmt(v):
    return str(int(v)) if float(v) == int(v) else f"{v:g}"


def tag(engine, params, density, reg):
    p = "_".join(f"{k}{fmt(v)}" for k, v in params.items())
    return "-".join(x for x in [engine, p, f"d{fmt(density)}", reg] if x)


def one(job, out):
    song, engine, params, density, reg, seed = job
    t = tag(engine, params, density, reg)
    d = os.path.join(out, "runs", t)
    os.makedirs(d, exist_ok=True)
    plan = os.path.join(d, f"{song}_s{seed}.mgl")  # one plan file per job: parallel jobs never share a file
    open(plan, "w", newline="\n", encoding="utf-8").write(make_plan(song, engine, params, density, reg))
    rec = {"song": song, "engine": engine, "params": params, "density": density, "register": reg, "seed": seed, "error": None}
    proj, mid = os.path.join(d, f"{song}_s{seed}.mgproj"), os.path.join(d, f"{song}_s{seed}.mid")
    c = run([EXE, "mgl", "compile", plan, "--seed", str(seed), "--out", mid, "--project", proj])
    if c.returncode or not os.path.exists(proj) or "error" in c.stderr.lower():
        rec["error"] = (c.stderr.strip() or c.stdout.strip())[-400:] or f"rc={c.returncode}"
        return rec
    SONGS_KEPT.keep(mid, t, song, seed, command=command_of(c.args), sources=[plan, proj])
    a = run([EXE, "analyze", proj])
    try:
        m = json.loads(a.stdout)["metrics"]
        rec.update({k: m[k].get("value") for k in METRICS if k in m})
    except (ValueError, KeyError) as e:
        rec["error"] = f"analyze: {e} {a.stderr[-200:]}"
        return rec
    f = run([sys.executable, "-I", FIT, proj])
    try:
        leads = [x for x in json.loads(f.stdout).values() if x["role"] == "lead"]
    except ValueError as e:
        rec["error"] = f"fit: {e} {f.stderr[-200:]}"
        return rec
    n = sum(x["notes"] for x in leads)
    rec["lead_notes"] = n
    if not n:
        rec["error"] = "lead track produced no notes"
        return rec
    sl = [x for x in leads if x["strong_beat_chord_tones"] is not None]  # None = no lead note on a strong beat
    rec["strong_ct"] = sum(x["strong_beat_chord_tones"] * x["notes"] for x in sl) / sum(x["notes"] for x in sl) if sl else None
    rec["ct_time"] = sum(x["chord_tone_time"] * x["notes"] for x in leads) / n
    rec["in_scale"] = sum(x["in_scale_time"] * x["notes"] for x in leads) / n
    return rec


def probes(out, params_by_engine):
    """Out-of-range, fractional and unknown parameter values: does validation reject, clamp or truncate them?"""
    res = []
    d = os.path.join(out, "probes")
    os.makedirs(d, exist_ok=True)
    for engine, ps in params_by_engine.items():
        cases = [{"bogus": 1.0}]
        for name, (lo, hi, df) in ps.items():
            cases += [{name: lo - 1}, {name: hi + 1}, {name: lo + 0.5}]
        for params in cases:
            plan = os.path.join(d, tag(engine, params, 1.0, "song") + ".mgl")
            open(plan, "w", newline="\n", encoding="utf-8").write(make_plan("pop_paper_planes", engine, params, 1.0, "song"))
            v = run([EXE, "mgl", "validate", plan])
            c = run([EXE, "mgl", "compile", plan, "--seed", "1", "--out", plan[:-4] + ".mid", "--project", plan[:-4] + ".mgproj"])
            if c.returncode == 0:
                SONGS_KEPT.keep(plan[:-4] + ".mid", "probes", os.path.basename(plan)[:-4], 1, command=command_of(c.args),
                                sources=[plan, plan[:-4] + ".mgproj"])
            msg = (c.stderr.strip() or c.stdout.strip()).splitlines()
            res.append({"engine": engine, "params": params, "validate_rc": v.returncode, "compile_rc": c.returncode,
                        "message": re.sub(r"^.*?: \d+:\d+: ", "", msg[-1]) if msg else ""})
    return res


def mean(xs):
    xs = [x for x in xs if x is not None]
    return sum(xs) / len(xs) if xs else None


def summarize(recs):
    groups = {}
    for r in recs:
        groups.setdefault(tag(r["engine"], r["params"], r["density"], r["register"]), []).append(r)
    rows = []
    for t, rs in groups.items():
        ok = [r for r in rs if not r["error"]]
        row = {"config": t, "engine": rs[0]["engine"], "params": rs[0]["params"], "density": rs[0]["density"],
               "register": rs[0]["register"], "runs": len(rs), "errors": len(rs) - len(ok),
               "error_songs": sorted({r["song"] for r in rs if r["error"]})}
        for k in ["strong_ct", "ct_time", "in_scale"] + METRICS:
            row[k] = mean([r.get(k) for r in ok])
        per_song = [mean([r["strong_ct"] for r in ok if r["song"] == s]) for s in SONGS]
        row["strong_ct_min_song"] = min((x for x in per_song if x is not None), default=None)
        # target: strong-beat CT >= 0.85, stepwise 0.6..0.75, interval entropy >= 0.5, no errors
        st, sw, ie = row["strong_ct"], row["melody.stepwise_ratio"], row["melody.interval_entropy"]
        row["meets_target"] = (row["errors"] == 0 and None not in (st, sw, ie) and st >= 0.85 and 0.6 <= sw <= 0.75 and ie >= 0.5)
        rows.append(row)
    return sorted(rows, key=lambda r: (r["engine"], r["config"]))


def main(out, summarize_only=False):
    os.makedirs(out, exist_ok=True)
    if summarize_only:  # re-summarize an existing runs.jsonl without re-running the sweep
        write_summary(out, [json.loads(l) for l in open(os.path.join(out, "runs.jsonl"))])
        return
    global SONGS_KEPT
    SONGS_KEPT = Songs("params-sweep")
    params_by_engine = {e: catalog_params(e) for e in ENGINES + REFERENCE}
    json.dump({e: {k: list(v) for k, v in p.items()} for e, p in params_by_engine.items()},
              open(os.path.join(out, "engine_params.json"), "w"), indent=1)
    jobs = [(s, e, p, d, reg, seed) for e in ENGINES + REFERENCE for p in grid(params_by_engine[e], e)
            for d in DENSITIES for reg in REGISTERS for s in SONGS for seed in SEEDS]
    print(f"{len(jobs)} runs", flush=True)
    recs = []
    with cf.ThreadPoolExecutor(max_workers=WORKERS) as ex:
        for i, r in enumerate(ex.map(lambda j: one(j, out), jobs)):
            recs.append(r)
            if i % 200 == 0:
                print(f"  {i}/{len(jobs)}", flush=True)
    with open(os.path.join(out, "runs.jsonl"), "w") as f:
        for r in recs:
            f.write(json.dumps(r) + "\n")
    json.dump(probes(out, {e: params_by_engine[e] for e in ENGINES}), open(os.path.join(out, "probes.json"), "w"), indent=1)
    write_summary(out, recs)


def write_summary(out, recs):
    rows = summarize(recs)
    json.dump(rows, open(os.path.join(out, "summary.json"), "w"), indent=1)
    for r in rows:
        print(f"{r['config']:58s} err={r['errors']:2d} sct={r['strong_ct']:.2f} ctt={r['ct_time']:.2f} "
              f"step={r['melody.stepwise_ratio']:.2f} ient={r['melody.interval_entropy']:.2f} "
              f"motif={r['melody.motif_recurrence']:.2f} range={r['melody.range_usage']:.2f} "
              f"coll={r['arrangement.register_collisions']:.2f}{' TARGET' if r['meets_target'] else ''}"
              if r["strong_ct"] is not None else f"{r['config']:58s} err={r['errors']} (all failed)")


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--summarize-only"]
    main(args[0] if args else "C:/GIT/MidiGenesis/out/params-2026-12-02", "--summarize-only" in sys.argv)
