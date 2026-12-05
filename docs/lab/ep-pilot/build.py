"""Lab pilot P0: 4-track EP from one album bible (see BIBLE.md, REPORT.md).
Static plan checks (theme length vs harmony loop, bars summed, notes crossing bar lines), compile seeds 1-3,
guards per seed (gate, register collisions, lead strong-beat chord tones via ../songs/fit.py, stepwise and
interval entropy over ALL lead tracks merged, chorus peak above verse), album checks (arc, motif recurrence,
neighbours) and seed-1 renders. Every compiled song (seeds 1-3) is kept in out/experiments/ep-pilot/<run-utc>/songs/
(RP-185, docs/lab/keep_songs.py); the committed midi/ folder holds the pilot's original seed-1 files and is no longer
written.
Usage: python -I build.py OUT_DIR [--no-render]"""
import json, math, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction as F

HERE = os.path.dirname(os.path.abspath(__file__))
B = os.path.normpath(os.path.join(HERE, "..", "..", "..", "build", "windows-msvc", "Release", "midigenesis.exe"))
FIT = os.path.normpath(os.path.join(HERE, "..", "songs", "fit.py"))
sys.path.insert(0, os.path.join(HERE, ".."))
from keep_songs import Songs, command_of  # noqa: E402
SONGS = None  # set in main(): this run's kept songs
SEEDS = [1, 2, 3]
TRACKS = ["01_ignition", "02_long_watch", "03_squall_line", "04_first_light"]
# arc template slots (BIBLE.md section 5)
SLOTS = {"01_ignition": "opener: most energy and brightness", "02_long_watch": "down: calm, slower",
         "03_squall_line": "up: tempo peak", "04_first_light": "closer: calmer but strong"}
# album motifs as written in BIBLE.md (pitches only; detection is transposition/augmentation invariant)
ALBUM_MOTIFS = {"BEACON": [69, 74, 76, 78, 76, 76, 73, 71, 69], "TIDE": [77, 76, 74, 72, 70, 72, 74, 76, 74]}
GUARD = dict(collisions=0.2, strong_ct=0.9, step_lo=0.6, step_hi=0.75, ient=0.5)
NAMES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def pitch(s):
    m = re.fullmatch(r"([A-G])([#b]*)(-?\d+)", s)
    return NAMES[m.group(1)] + m.group(2).count("#") - m.group(2).count("b") + 12 * (int(m.group(3)) + 1)


def dur(s):
    m = re.fullmatch(r"(\d+)/(\d+)(\.*)(?:t(\d+)(?::(\d+))?)?", s)
    d = F(int(m.group(1)), int(m.group(2)))
    d = d * (2 - F(1, 2 ** len(m.group(3))))
    if m.group(4):
        d = d * F(int(m.group(5) or 2), int(m.group(4)))
    return d


def block(line):
    return [x.strip() for x in line[line.index("{") + 1:line.rindex("}")].split(";") if x.strip()]


def parse(path):
    """Minimal parser for the subset used here: meter, sections, harmonies, themes, phrases, tracks."""
    plan = {"sections": [], "harm": {}, "themes": {}, "phrases": {}, "tracks": {}, "meter": F(1)}
    for raw in open(path, encoding="utf-8"):
        line = raw.split("//")[0].strip()
        if line.startswith("METER") and " AT " not in line:
            n, d = line.split()[1].split("/"); plan["meter"] = F(int(n), int(d))
        elif line.startswith("KEY"):
            plan["key"] = line.split()[1]
        elif line.startswith("TEMPO") and " AT " not in line:
            plan["tempo"] = int(line.split()[1])
        elif line.startswith("SECTION"):
            t = line.split()
            items = dict((x.split()[0], x.split(None, 1)[1]) for x in block(line)) if "{" in line else {}
            plan["sections"].append({"name": t[1], "bars": int(t[2]), "type": items.get("TYPE", "").lower(),
                                     "energy": float(items.get("ENERGY", "0.5").split()[0]), "harmony": items.get("HARMONY", "main")})
        elif line.startswith("HARMONY"):
            name = line.split()[1] if line.split()[1] != "{" else "main"
            plan["harm"][name] = len(block(line)[0].split("|"))
        elif line.startswith("THEME"):
            name = line.split()[1]
            items = block(line)
            th = {"from": line.split()[3] if " FROM " in line else None, "pitches": None, "durs": None, "factor": F(1), "ops": []}
            for it in items:
                k, v = it.split(None, 1)
                if k == "MOTIF":
                    th["pitches"] = [None if x == "R" else pitch(x) for x in v.split()]
                elif k == "RHYTHM":
                    th["durs"] = [dur(x) for x in v.split()]
                elif k == "TRANSFORM":
                    op, arg = v.split(None, 1)
                    th["ops"].append((op, arg))
            plan["themes"][name] = th
        elif line.startswith("PHRASE"):
            plan["phrases"][line.split()[1]] = block(line)
        elif line.startswith("TRACK"):
            name = line.split()[1]
            items = block(line.split("; IN ")[0] + " }" if "; IN " in line else line)
            tr = {}
            for it in items:
                if " " in it:
                    k, v = it.split(None, 1); tr[k] = v
            tr["sections"] = [s.strip() for s in tr.get("SECTIONS", "").split(",") if s.strip()] or [s["name"] for s in plan["sections"]]
            plan["tracks"][name] = tr
    return plan


def theme_notes(plan, name):
    """[(pitch|None, duration)] for a theme or phrase, with TRANSPOSE/INVERT/AUGMENT/DIMINISH/RETROGRADE/FRAGMENT."""
    if name in plan["phrases"]:
        out = []
        for item in plan["phrases"][name]:
            t = item.split()
            if t[0] == "REST":
                out.append((None, dur(t[1]))); continue
            seq = theme_notes(plan, t[0])
            ops = list(zip(t[1::2], t[2::2]))
            out += apply(seq, ops)
        return out
    th = plan["themes"][name]
    if th["from"]:
        seq = theme_notes(plan, th["from"])
    else:
        seq = list(zip(th["pitches"], th["durs"] or [F(1, 4)] * len(th["pitches"])))
    return apply(seq, th["ops"])


def apply(seq, ops):
    for op, arg in ops:
        if op == "TRANSPOSE":
            seq = [(p + int(arg) if p is not None else None, d) for p, d in seq]
        elif op == "INVERT":
            ax = pitch(arg); seq = [(2 * ax - p if p is not None else None, d) for p, d in seq]
        elif op == "AUGMENT":
            seq = [(p, d * F(arg)) for p, d in seq]
        elif op == "DIMINISH":
            seq = [(p, d / F(arg)) for p, d in seq]
        elif op == "RETROGRADE":
            seq = seq[::-1]
        elif op == "FRAGMENT":
            a, b = map(int, arg.split("..")); seq = seq[a - 1:b]
    return seq


def static_checks(plan):
    """Theme length = harmony loop (or a multiple), sections are multiples of the theme, notes do not cross bar lines."""
    issues, info = [], {}
    bar = plan["meter"]
    secs = {s["name"]: s for s in plan["sections"]}
    for s in plan["sections"]:
        loop = plan["harm"].get(s["harmony"], 0)
        if s["type"] not in ("intro", "outro") and s["bars"] < 8:
            issues.append(f"section {s['name']} has {s['bars']} bars (< 8)")
        if loop and s["bars"] % loop:
            issues.append(f"section {s['name']} {s['bars']} bars is not a multiple of loop {loop}")
    for tn, tr in plan["tracks"].items():
        if "THEME" not in tr:
            continue
        seq = theme_notes(plan, tr["THEME"])
        total = sum(d for _, d in seq)
        bars = total / bar
        pos, crossing = F(0), 0
        for p, d in seq:
            if p is not None and (pos % bar) + d > bar:
                crossing += 1
            pos += d
        info[tn] = {"theme": tr["THEME"], "bars": float(bars), "notes": sum(1 for p, _ in seq if p is not None),
                    "range": [min(p for p, _ in seq if p is not None), max(p for p, _ in seq if p is not None)], "crossing_barline": crossing}
        if bars.denominator != 1:
            issues.append(f"{tn}: theme {tr['THEME']} is {bars} bars (not whole bars)")
        for sn in tr["sections"]:
            loop = plan["harm"].get(secs[sn]["harmony"], 0)
            if bars.denominator == 1 and loop and (int(bars) % loop and loop % int(bars) or secs[sn]["bars"] % int(bars)):
                issues.append(f"{tn}: theme {bars} bars vs loop {loop} / section {sn} {secs[sn]['bars']} bars")
            if bars.denominator == 1 and loop and loop % int(bars) == 0 and int(bars) != loop:
                issues.append(f"{tn}: theme {bars} bars is shorter than loop {loop} in {sn} (drifts against the chords)")
        if crossing:
            issues.append(f"{tn}: {crossing} notes cross a bar line")
    return issues, info


def run(args):
    return subprocess.run([B] + args, capture_output=True, text=True)


def load(path):
    return json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])


def entropy(counts):
    n = sum(counts.values())
    return -sum(c / n * math.log2(c / n) for c in counts.values() if c)


def lead_line(p):
    """All lead-role tracks merged in time, top note per onset (same rule as analyze's melodyLine, but all leads)."""
    top = {}
    for t in p["tracks"]:
        if t.get("role") == "lead":
            for n in t["notes"]:
                if n[1] not in top or n[3] > top[n[1]][3]:
                    top[n[1]] = n
    return [top[k] for k in sorted(top)]


def melody_metrics(line):
    iv = [b[3] - a[3] for a, b in zip(line, line[1:])]
    nz = [x for x in iv if x]
    steps = sum(1 for x in iv if 1 <= abs(x) <= 2)
    ivh = {}
    for x in iv:
        ivh[min(12, abs(x))] = ivh.get(min(12, abs(x)), 0) + 1
    return {"stepwise": steps / len(nz) if nz else 0, "interval_entropy": entropy(ivh) / math.log2(13) if iv else 0,
            "range": [min(n[3] for n in line), max(n[3] for n in line)] if line else None}


def section_spans(p):
    ppq = p["time"]["ppq"]
    m = p["time"]["meters"][0] if p["time"].get("meters") else {"numerator": 4, "denominator": 4}
    bar = ppq * 4 * m.get("numerator", 4) // m.get("denominator", 4)
    return [(s["label"], s["type"], s["startBar"] * bar, (s["startBar"] + s["bars"]) * bar) for s in p["sections"]]


def peaks(p):
    """Highest lead pitch per section type."""
    spans, out = section_spans(p), {}
    for n in lead_line(p):
        for lab, typ, a, b in spans:
            if a <= n[1] < b:
                out[typ] = max(out.get(typ, 0), n[3])
    return out


def find_motif(line, motif):
    """Transposition- and rhythm-invariant search of a motif's interval sequence (prime, inversion, retrograde)."""
    iv = [b[3] - a[3] for a, b in zip(line, line[1:])]
    m = [b - a for a, b in zip(motif, motif[1:])]
    forms = {"prime": m, "inversion": [-x for x in m], "retrograde": [-x for x in m[::-1]], "retrograde_inversion": m[::-1]}
    hits = {}
    for k, f in forms.items():
        c = sum(1 for i in range(len(iv) - len(f) + 1) if iv[i:i + len(f)] == f)
        if c:
            hits[k] = c
    return hits


def one_seed(out, name, seed):
    path = os.path.join(HERE, name + ".mgl")
    mid, proj = os.path.join(out, f"{name}_s{seed}.mid"), os.path.join(out, f"{name}_s{seed}.mgproj")
    c = run(["mgl", "compile", path, "--seed", str(seed), "--out", mid, "--project", proj])
    if c.returncode:
        return {"seed": seed, "error": (c.stdout + c.stderr)[-400:]}
    SONGS.keep(mid, "ep", name, seed, command=command_of(c.args), sources=[path, proj])
    a = json.loads(run(["analyze", proj]).stdout)
    f = json.loads(subprocess.run([sys.executable, "-I", FIT, proj], capture_output=True, text=True).stdout)
    p = load(proj)
    leads = {k: x for k, x in f.items() if x["role"] == "lead"}
    nl = sum(x["notes"] for x in leads.values())
    sbc = sum((x["strong_beat_chord_tones"] or 0) * x["notes"] for x in leads.values()) / max(1, nl)
    line = lead_line(p)
    mm = melody_metrics(line)
    pk = peaks(p)
    ppq = p["time"]["ppq"]; mpq = p["time"]["tempos"][0]["microsPerQuarter"]
    end = max(n[1] + n[2] for t in p["tracks"] for n in t["notes"])
    secs = end / ppq * mpq / 1e6
    pitched = [n for t in p["tracks"] if t.get("role") not in ("drums", "percussion") for n in t["notes"]]
    alln = [n for t in p["tracks"] for n in t["notes"]]
    r = {"seed": seed, "gate": a["hardGatePassed"],
         "collisions": a["metrics"]["arrangement.register_collisions"].get("value"),
         "lead_strong_ct": round(sbc, 3), "lead_fit": leads,
         "stepwise_all_leads": round(mm["stepwise"], 3), "interval_entropy_all_leads": round(mm["interval_entropy"], 3),
         "lead_range": mm["range"],
         "analyze_first_lead": {k: a["metrics"][k].get("value") for k in ("melody.stepwise_ratio", "melody.interval_entropy", "melody.motif_recurrence", "melody.range_usage")},
         "peaks": pk, "chorus_peak_above_verse": pk.get("chorus", 0) > pk.get("verse", 0),
         "seconds": round(secs, 1), "notes_per_sec": round(len(alln) / secs, 2), "pitched_notes_per_sec": round(len(pitched) / secs, 2),
         "mean_velocity": round(sum(n[4] for n in alln) / len(alln), 1),
         "motifs": {m: find_motif(line, v) for m, v in ALBUM_MOTIFS.items()}}
    r["guards"] = {"gate": r["gate"], "collisions": r["collisions"] is not None and r["collisions"] <= GUARD["collisions"],
                   "strong_ct": sbc >= GUARD["strong_ct"], "stepwise": GUARD["step_lo"] <= mm["stepwise"] <= GUARD["step_hi"],
                   "interval_entropy": mm["interval_entropy"] >= GUARD["ient"], "chorus_peak": r["chorus_peak_above_verse"]}
    return r


def main(out, render=True):
    global SONGS
    os.makedirs(out, exist_ok=True)
    SONGS = Songs("ep-pilot")
    plans, summary = {}, {"tracks": {}, "album": {}}
    for name in TRACKS:
        plan = parse(os.path.join(HERE, name + ".mgl"))
        v = run(["mgl", "validate", os.path.join(HERE, name + ".mgl")])
        issues, info = static_checks(plan)
        plans[name] = plan
        summary["tracks"][name] = {"slot": SLOTS[name], "validate": v.stdout.strip() or v.stderr.strip(), "static_issues": issues,
                                   "themes": info, "key": plan["key"], "tempo": plan["tempo"],
                                   "form": [s["type"] for s in plan["sections"]],
                                   "plan_energy": round(sum(s["energy"] * s["bars"] for s in plan["sections"]) / sum(s["bars"] for s in plan["sections"]), 3),
                                   "bars": sum(s["bars"] for s in plan["sections"])}
    jobs = [(n, s) for n in TRACKS for s in SEEDS]
    with ThreadPoolExecutor(4) as ex:
        res = list(ex.map(lambda j: (j, one_seed(out, *j)), jobs))
    for (n, s), r in res:
        summary["tracks"][n].setdefault("seeds", []).append(r)
    if render:
        def rend(n):
            return n, run(["render", os.path.join(out, f"{n}_s1.mgproj"), "--out", os.path.join(out, f"{n}_s1.wav")]).returncode
        with ThreadPoolExecutor(4) as ex:
            for n, rc in ex.map(rend, TRACKS):
                summary["tracks"][n]["render_s1"] = rc == 0
    # album checks
    rows = []
    for n in TRACKS:
        t = summary["tracks"][n]
        ok = [r for r in t["seeds"] if "error" not in r]
        avg = lambda k: round(sum(r[k] for r in ok) / len(ok), 3) if ok else None
        rows.append({"track": n, "key": t["key"], "tempo": t["tempo"], "plan_energy": t["plan_energy"], "bars": t["bars"],
                     "seconds": ok[0]["seconds"] if ok else None, "notes_per_sec": avg("notes_per_sec"),
                     "pitched_notes_per_sec": avg("pitched_notes_per_sec"), "mean_velocity": avg("mean_velocity"),
                     "motifs_s1": ok[0]["motifs"] if ok else None, "form": t["form"]})
    alb = summary["album"]
    alb["rows"] = rows
    tempos = [r["tempo"] for r in rows]; en = [r["plan_energy"] for r in rows]; dens = [r["notes_per_sec"] for r in rows]
    alb["opener_highest_plan_energy"] = en[0] == max(en)
    if None in dens:
        print("some tracks failed every seed; album checks skipped"); json.dump(summary, open(os.path.join(out, "summary.json"), "w"), indent=1)
        dens = [d or 0 for d in dens]
    alb["opener_highest_density"] = dens[0] == max(dens)
    alb["energy_alternates"] = all((en[i + 1] - en[i]) * (en[i + 2] - en[i + 1]) < 0 for i in range(len(en) - 2))
    alb["density_alternates"] = all((dens[i + 1] - dens[i]) * (dens[i + 2] - dens[i + 1]) < 0 for i in range(len(dens) - 2))
    alb["tempo_peak_middle"] = tempos.index(max(tempos)) not in (0, len(tempos) - 1)
    alb["closer_calmer_than_opener"] = en[-1] < en[0] and dens[-1] < dens[0]
    alb["every_track_has_album_motif"] = all(r["motifs_s1"] and any(r["motifs_s1"].values()) for r in rows)
    alb["neighbours_distinct"] = [not (a["key"] == b["key"] and a["tempo"] == b["tempo"] and a["form"] == b["form"]) for a, b in zip(rows, rows[1:])]
    json.dump(summary, open(os.path.join(out, "summary.json"), "w"), indent=1)
    for n in TRACKS:
        t = summary["tracks"][n]
        print(f"== {n} [{t['slot']}] {t['key']} {t['tempo']} bpm, {t['bars']} bars, plan energy {t['plan_energy']}")
        for i in t["static_issues"]:
            print("   static:", i)
        for r in t["seeds"]:
            if "error" in r:
                print("   seed", r["seed"], "ERROR", r["error"]); continue
            g = r["guards"]
            print(f"   s{r['seed']} gate={r['gate']} coll={r['collisions']:.3f} strongCT={r['lead_strong_ct']:.2f} step={r['stepwise_all_leads']:.2f} "
                  f"ient={r['interval_entropy_all_leads']:.2f} range={r['lead_range']} peaks={r['peaks']} n/s={r['notes_per_sec']} "
                  f"FAIL={[k for k, v in g.items() if not v]} motifs={r['motifs']}")
    print(json.dumps({k: v for k, v in alb.items() if k != "rows"}, indent=1))
    for r in rows:
        print(f"   {r['track']:16s} {r['key']:8s} {r['tempo']:4d} energy={r['plan_energy']:.2f} n/s={r['notes_per_sec']} vel={r['mean_velocity']} {r['seconds']}s")


if __name__ == "__main__":
    main(sys.argv[1], render="--no-render" not in sys.argv)
