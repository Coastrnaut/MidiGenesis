"""MG-621 owner amendment 2026-12-03 (sentence redesign): guard measurement (offline, symbolic metrics only; nobody
listened to these outputs).

Compiles the four docs/lab/songs/*_E.mgl plans with only the lead track changed (the measure_snap.py plan surgery), seeds
1-3, and reports for phrase_sentence (unit_bars 1..4) and phrase_compound_period, chord_snap 0 and 1:
- strong-beat chord tones (docs/lab/songs/fit.py): mean of 12 runs and the lowest song mean (over seeds);
- melody.motif_recurrence (`midigenesis analyze`): mean and the lowest run;
- the relative guard: snap-on mean >= snap-off mean - 0.02;
- the anti-loop guard: the longest run of bars that each copy the bar before (pitches, onsets within the bar and
  durations equal), the research definition of docs/lab/mg621-sentence (re-implemented here, docs/lab is read-only);
- bar-copy share and the longest exactly repeated span (bars), reported, not capped.
With a baseline binary it also compares every snap-off project's notes, all tracks (all five chord-blind engines, defaults) note by note
against the pre-change build (byte identity of the generated notes).

Usage: python -I measure_sentence_guards.py BUILD_DIR [BASELINE_EXE]
Writes <repo>/out/mg621-guards/ (gitignored) and prints a table. At most 4 helper processes at once."""
import concurrent.futures as cf
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
FIT = os.path.join(ROOT, "docs", "lab", "songs", "fit.py")
SONGS_DIR = os.path.join(ROOT, "docs", "lab", "songs")
OUT = os.path.join(ROOT, "out", "mg621-guards")
SONGS = ["folk_hill_road", "lofi_window_seat", "pop_paper_planes", "synthwave_night_drive"]
SEEDS = [1, 2, 3]
FIVE = ["antecedent_consequent", "motif_interpolation", "motif_interval_contraction", "motif_sequence_up", "phrase_sentence"]
CONFIGS = [("phrase_sentence", {}), ("phrase_sentence", {"unit_bars": 1}), ("phrase_sentence", {"unit_bars": 3}),
           ("phrase_sentence", {"unit_bars": 4}), ("phrase_compound_period", {})]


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


def load(path):
    return json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])


def lead_notes(p):
    lead = [t for t in p["tracks"] if t.get("role") == "lead"][0]
    return sorted(lead["notes"], key=lambda n: (n[1], n[3]))


def guards(p, notes):
    ppq = p["time"]["ppq"]
    m = p["time"]["meters"][0]
    bar = ppq * 4 // m["denominator"] * m["numerator"]
    toks = [(b[3] - a[3], b[1] - a[1], a[2]) for a, b in zip(notes, notes[1:])]
    n = len(toks)
    best, best_i = 0, 0
    prev = [0] * (n + 1)
    for i in range(1, n + 1):
        cur = [0] * (n + 1)
        for j in range(i + 1, n + 1):
            if toks[i - 1] == toks[j - 1] and prev[j - 1] < j - i:
                cur[j] = prev[j - 1] + 1
                if cur[j] > best:
                    best, best_i = cur[j], i
        prev = cur
    span = 0.0
    if best:
        first, last = notes[best_i - best], notes[best_i]
        span = (last[1] + last[2] - first[1]) / bar
    bars = {}
    for x in notes:
        bars.setdefault(x[1] // bar, []).append((x[1] % bar, x[2], x[3]))
    keys = sorted(bars)
    seen, copies, run_len, longest = set(), 0, 0, 0
    for i, b in enumerate(keys):
        sig = tuple(bars[b])
        copies += sig in seen
        seen.add(sig)
        if i and keys[i - 1] == b - 1 and tuple(bars[b - 1]) == sig:
            run_len += 1
            longest = max(longest, run_len)
        else:
            run_len = 0
    return {"longest_repeat_bars": round(span, 2), "bar_copy_share": copies / len(keys) if keys else 0.0, "consecutive_copies": longest}


def compile_one(exe, tag, song, engine, params, seed):
    d = os.path.join(OUT, tag, engine + "".join(f"_{k}{v}" for k, v in params.items()))
    os.makedirs(d, exist_ok=True)
    base = os.path.join(d, f"{song}_s{seed}")
    open(base + ".mgl", "w", newline="\n", encoding="utf-8").write(make_plan(song, engine, params))
    c = run([exe, "mgl", "compile", base + ".mgl", "--seed", str(seed), "--out", base + ".mid", "--project", base + ".mgproj"])
    if c.returncode or not os.path.exists(base + ".mgproj"):
        return None, (c.stderr.strip() or c.stdout.strip())[-300:] or f"rc={c.returncode}"
    return base + ".mgproj", None


def measure(job):
    exe, song, engine, params, seed = job
    rec = {"song": song, "engine": engine, "params": params, "seed": seed, "error": None}
    path, err = compile_one(exe, "new", song, engine, params, seed)
    if err:
        rec["error"] = err
        return rec
    a = run([exe, "analyze", path])
    rec["rec"] = json.loads(a.stdout)["metrics"]["melody.motif_recurrence"]["value"]
    f = run([sys.executable, "-I", FIT, path])
    leads = [x for x in json.loads(f.stdout).values() if x["role"] == "lead"]
    sl = [x for x in leads if x["strong_beat_chord_tones"] is not None]
    rec["ct"] = sum(x["strong_beat_chord_tones"] * x["notes"] for x in sl) / sum(x["notes"] for x in sl)
    p = load(path)
    rec.update(guards(p, lead_notes(p)))
    return rec


def identity(job):
    exe, baseline, song, engine, seed = job
    params = {"chord_snap": 0}
    a, ea = compile_one(exe, "new-off", song, engine, params, seed)
    b, eb = compile_one(baseline, "baseline-off", song, engine, params, seed)
    if ea or eb:
        return (song, engine, seed, f"error {ea or eb}")
    na = [[n[1:5] for n in t["notes"]] for t in load(a)["tracks"]]  # every track's notes (onset, duration, pitch, velocity)
    nb = [[n[1:5] for n in t["notes"]] for t in load(b)["tracks"]]
    return (song, engine, seed, "same" if na == nb else "DIFFERENT")


def mean(xs):
    return sum(xs) / len(xs) if xs else None


def main():
    build = sys.argv[1]
    exe = os.path.abspath(os.path.join(build, "midigenesis.exe"))
    baseline = os.path.abspath(sys.argv[2]) if len(sys.argv) > 2 else None
    os.makedirs(OUT, exist_ok=True)
    jobs = [(exe, s, e, dict(p, chord_snap=snap), seed) for e, p in CONFIGS for snap in (0, 1) for s in SONGS for seed in SEEDS]
    with cf.ThreadPoolExecutor(max_workers=4) as ex:
        recs = list(ex.map(measure, jobs))
    open(os.path.join(OUT, "runs.jsonl"), "w", encoding="utf-8").write("".join(json.dumps(r) + "\n" for r in recs))
    print(f"binary: {exe}")
    print("| engine | params | snap | runs | errors | CT mean | CT min song | rec. mean | rec. min run | relative guard | max consecutive copies | bar copies | longest repeat (bars) |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    verdict = {}
    for e, p in CONFIGS:
        off_mean = None
        for snap in (0, 1):
            rs = [r for r in recs if r["engine"] == e and r["params"] == dict(p, chord_snap=snap)]
            ok = [r for r in rs if not r["error"]]
            ct = mean([r["ct"] for r in ok])
            per_song = [mean([r["ct"] for r in ok if r["song"] == s]) for s in SONGS]
            rec = mean([r["rec"] for r in ok])
            rmin = min(r["rec"] for r in ok)
            cmax = max(r["consecutive_copies"] for r in ok)
            if snap == 0:
                off_mean = rec
                rel = "-"
            else:
                rel = f"{rec:.3f} vs {off_mean - 0.02:.3f} ({'ok' if rec >= off_mean - 0.02 else 'MISS'})"
                verdict[(e, json.dumps(p))] = {"ct": ct, "ct_min_song": min(per_song), "rec": rec, "rec_min": rmin,
                                               "relative_ok": rec >= off_mean - 0.02, "copies": cmax, "errors": len(rs) - len(ok)}
            ptxt = ", ".join(f"{k} {v}" for k, v in p.items()) or "defaults"
            print(f"| {e} | {ptxt} | {snap} | {len(rs)} | {len(rs) - len(ok)} | {ct:.3f} | {min(per_song):.3f} | {rec:.3f} | {rmin:.3f} | {rel} | "
                  f"{cmax} | {mean([r['bar_copy_share'] for r in ok]):.3f} | {max(r['longest_repeat_bars'] for r in ok):.1f} |")
    d = verdict[("phrase_sentence", "{}")]
    u4 = verdict[("phrase_sentence", json.dumps({"unit_bars": 4}))]
    checks = [("CT mean >= 0.85", d["ct"] >= 0.85), ("CT every song >= 0.82", d["ct_min_song"] >= 0.82),
              ("recurrence mean >= 0.75", d["rec"] >= 0.75), ("recurrence every run >= 0.70", d["rec_min"] >= 0.70),
              ("snap-on recurrence >= snap-off - 0.02", d["relative_ok"]), ("max consecutive bar copies <= 1", d["copies"] <= 1),
              ("unit_bars 4 CT >= 0.85 and recurrence >= 0.7", u4["ct"] >= 0.85 and u4["rec"] >= 0.7), ("no compile errors", d["errors"] == 0)]
    print("\nSC-006 (phrase_sentence, defaults, chord_snap 1):")
    for name, ok in checks:
        print(f"  {name}: {'met' if ok else 'NOT met'}")
    if baseline:
        ijobs = [(exe, baseline, s, e, seed) for e in FIVE + ["phrase_compound_period"] for s in SONGS for seed in SEEDS]
        with cf.ThreadPoolExecutor(max_workers=4) as ex:
            res = list(ex.map(identity, ijobs))
        diff = [r for r in res if r[3] != "same"]
        print(f"\nsnap-off projects (notes of every track) vs baseline {baseline}: {len(res) - len(diff)} of {len(res)} identical")
        for r in diff:
            print("  ", r)
        checks.append(("snap off identical", not diff))
    print(f"\nverdict: SC-006 {'met' if all(ok for _, ok in checks) else 'NOT met'}")


if __name__ == "__main__":
    main()
