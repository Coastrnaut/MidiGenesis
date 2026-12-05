"""MG-621 research lab: melody.motif_recurrence of offline in-repo reference material (no corpora downloaded).

References: the AI-written THEME melodies of the lab songs (docs/lab/songs/*_H.mgl, docs/lab/songs2/*_H.mgl; written
by Claude in earlier lab rounds, not engine output and not human-composed), compiled at seeds 1-3 and scored with
`midigenesis analyze` (whole-song melody line, MG-617) and with the per-section split (each lead section scored on its
own with the same 4-gram rule) to separate within-section from cross-section recurrence. Also scores the phrase_sentence
projects from sentence_lab.py the same way.

Every compiled reference song is also kept in out/experiments/mg621-reference-recurrence/<run-utc>/songs/ (RP-185).

Usage: python -I reference_recurrence.py EXE OUTDIR [SENTENCE_LAB_OUTDIR]"""
import concurrent.futures as cf
import glob
import importlib.util
import json
import os
import subprocess
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
_spec = importlib.util.spec_from_file_location("sentence_lab", os.path.join(HERE, "sentence_lab.py"))
LAB = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(LAB)
from keep_songs import Songs, command_of  # noqa: E402  (docs/lab is on sys.path via sentence_lab)
KEPT = None  # set in main(): this run's kept songs


class _Bar:
    def __init__(self, bar):
        self.bar = bar


def guards(path):
    p = json.loads(open(path, encoding="utf-8").read().split(chr(10), 1)[1])
    m = p["time"]["meters"][0]
    bar = p["time"]["ppq"] * 4 * m["numerator"] // m["denominator"]
    top = {}
    for t in p["tracks"]:
        if t.get("role") == "lead":
            for n in t["notes"]:
                if n[1] not in top or n[3] > top[n[1]][3]:
                    top[n[1]] = n
    return LAB.repetition_guards(_Bar(bar), [top[k] for k in sorted(top)])


def run(args):
    return subprocess.run(args, capture_output=True, text=True, timeout=300)


def rec(line):
    iv = [b - a for a, b in zip(line, line[1:])]
    g = Counter(tuple(iv[i:i + 4]) for i in range(len(iv) - 3))
    tot = sum(g.values())
    return sum(c for c in g.values() if c > 1) / tot if tot else None


def split(path):
    p = json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])
    m = p["time"]["meters"][0]
    bar = p["time"]["ppq"] * 4 * m["numerator"] // m["denominator"]
    top = {}
    for t in p["tracks"]:
        if t.get("role") == "lead":
            for n in t["notes"]:
                if n[1] not in top or n[3] > top[n[1]]:
                    top[n[1]] = n[3]
    per = []
    for s in p["sections"]:
        a, b = s["startBar"] * bar, (s["startBar"] + s["bars"]) * bar
        line = [top[k] for k in sorted(top) if a <= k < b]
        if len(line) >= 8:
            per.append((len(line), rec(line)))
    w = sum(n for n, _ in per)
    return sum(n * r for n, r in per) / w if w else None


def one(job):
    exe, out, mgl, seed = job
    base = os.path.join(out, os.path.splitext(os.path.basename(mgl))[0] + f"_s{seed}")
    c = run([exe, "mgl", "compile", mgl, "--seed", str(seed), "--out", base + ".mid", "--project", base + ".mgproj"])
    if c.returncode:
        return {"mgl": mgl, "seed": seed, "error": (c.stderr or c.stdout)[-200:]}
    KEPT.keep(base + ".mid", os.path.basename(os.path.dirname(mgl)), os.path.splitext(os.path.basename(mgl))[0], seed,
              command=command_of(c.args), sources=[mgl, base + ".mgproj"])
    return score(exe, base + ".mgproj", {"mgl": os.path.relpath(mgl, ROOT).replace("\\", "/"), "seed": seed})


def score(exe, path, rec_):
    a = json.loads(run([exe, "analyze", path]).stdout)["metrics"]
    rec_.update({"motif_recurrence": a["melody.motif_recurrence"]["value"], "explanation": a["melody.motif_recurrence"]["explanation"],
                 "within_section_recurrence": split(path), "error": None})
    rec_.update(guards(path))
    return rec_


def main(exe, out, lab=None):
    global KEPT
    os.makedirs(out, exist_ok=True)
    KEPT = Songs("mg621-reference-recurrence")
    mgls = sorted(glob.glob(os.path.join(ROOT, "docs", "lab", "songs", "*_H.mgl")) + glob.glob(os.path.join(ROOT, "docs", "lab", "songs2", "*_H.mgl")))
    jobs = [(exe, out, m, s) for m in mgls for s in (1, 2, 3)]
    with cf.ThreadPoolExecutor(max_workers=4) as ex:
        rs = list(ex.map(one, jobs))
    if lab:
        extra = []
        for sub in ["compile/phrase_sentence_chord_snap0", "compile/phrase_sentence_chord_snap1", "variants/C-sec_hybrid_u2", "variants/C_hybrid_u2"]:
            for f in sorted(glob.glob(os.path.join(lab, sub, "*.mgproj"))):
                extra.append((f, sub))
        with cf.ThreadPoolExecutor(max_workers=4) as ex:
            rs += list(ex.map(lambda x: score(exe, x[0], {"mgl": x[1] + "/" + os.path.basename(x[0]), "seed": None}), extra))
    groups = {}
    for r in rs:
        if r["error"]:
            print("error", r)
            continue
        key = r["mgl"].rsplit("/", 1)[0] if r["seed"] is None else r["mgl"]
        groups.setdefault(key, []).append(r)
    print("| material | runs | motif rec. (whole song) | min | within-section motif rec. | longest repeat (bars, max) | bar copies | max consecutive copies |")
    print("|---|---|---|---|---|---|---|---|")
    summary = {}
    for k, v in groups.items():
        m = sum(r["motif_recurrence"] for r in v) / len(v)
        w = [r["within_section_recurrence"] for r in v if r["within_section_recurrence"] is not None]
        summary[k] = {"runs": len(v), "motif_recurrence": m, "min": min(r["motif_recurrence"] for r in v),
                      "within_section": sum(w) / len(w) if w else None,
                      "longest_repeat_bars_max": max(r["longest_repeat_bars"] for r in v),
                      "bar_copy_share": sum(r["bar_copy_share"] for r in v) / len(v),
                      "longest_consecutive_bar_copies_max": max(r["longest_consecutive_bar_copies"] for r in v)}
        ws = f"{summary[k]['within_section']:.3f}" if w else "n/a"
        print(f"| {k} | {len(v)} | {m:.3f} | {summary[k]['min']:.3f} | {ws} | {summary[k]['longest_repeat_bars_max']:.1f} | "
              f"{summary[k]['bar_copy_share']:.3f} | {summary[k]['longest_consecutive_bar_copies_max']} |")
    json.dump({"summary": summary, "runs": rs}, open(os.path.join(out, "reference_recurrence.json"), "w", encoding="utf-8"), indent=1)


if __name__ == "__main__":
    main(*sys.argv[1:])
