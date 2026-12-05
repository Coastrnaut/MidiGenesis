"""MG-621 research lab: prototype phrase_sentence redesigns without changing the engine (offline, symbolic metrics only;
nobody listened to these outputs).

Stage 1 (reproduce): compiles the four docs/lab/songs/*_E.mgl plans with only the lead track changed to
`ENGINE phrase_sentence` (same plan surgery as .autonomy/evidence/MG-621/measure_snap.py), chord_snap 0/1, unit_bars
default (2) and 4, seeds 1-3, and scores each run the same way as measure_snap.py (fit.py strong-beat chord tones;
`midigenesis analyze` motif recurrence, stepwise ratio, interval entropy).

Stage 2 (variants): takes the real default-parameter outputs (snap on, and snap off for D) and rewrites only the lead
track's notes in Python to emulate each redesign, keeping the engine's own rhythm cells, register and chord map; writes a
new .mgproj (content hash recomputed) and rescores it with the same CLI `analyze` and strong-beat measure.

Usage: python -I sentence_lab.py EXE OUTDIR RESULTS_JSON
At most 4 helper processes at once. Every compiled song and every variant project is also kept in
out/experiments/mg621-sentence-lab/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py)."""
import concurrent.futures as cf
import hashlib
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
SONGS_DIR = os.path.join(ROOT, "docs", "lab", "songs")
FIT = os.path.join(SONGS_DIR, "fit.py")
sys.path.insert(0, os.path.join(ROOT, "docs", "lab"))
from keep_songs import Songs, command_of  # noqa: E402
KEPT = None  # set in main(): this run's kept songs
SONGS = ["folk_hill_road", "lofi_window_seat", "pop_paper_planes", "synthwave_night_drive"]
SEEDS = [1, 2, 3]
METRICS = ["melody.motif_recurrence", "melody.stepwise_ratio", "melody.interval_entropy"]
MODES = {"major": [0, 2, 4, 5, 7, 9, 11], "minor": [0, 2, 3, 5, 7, 8, 10], "dorian": [0, 2, 3, 5, 7, 9, 10],
         "mixolydian": [0, 2, 4, 5, 7, 9, 10], "phrygian": [0, 1, 3, 5, 7, 8, 10], "lydian": [0, 2, 4, 6, 7, 9, 11]}
NOTE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def run(args, timeout=180):
    try:
        return subprocess.run(args, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return subprocess.CompletedProcess(args, 124, "", "timeout")


# ---------------------------------------------------------------- plan surgery (as measure_snap.py)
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


def register_of(song):
    m = re.search(r"REGISTER ([A-G])(-?\d)\.\.([A-G])(-?\d);", lead_line(open(os.path.join(SONGS_DIR, f"{song}_E.mgl"), encoding="utf-8").read()))
    return NOTE[m.group(1)] + 12 * (int(m.group(2)) + 1), NOTE[m.group(3)] + 12 * (int(m.group(4)) + 1)


# ---------------------------------------------------------------- project io
def load(path):
    return json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])


def save(p, path):
    body = json.dumps(p, indent=1, sort_keys=True)
    head = json.dumps({"contentSha256": hashlib.sha256(body.encode("utf-8")).hexdigest(), "format": "midigenesis.project", "formatVersion": 1},
                      separators=(",", ":"))
    open(path, "w", encoding="utf-8", newline="\n").write(head + "\n" + body + "\n")


def lead_of(p):
    return [t for t in p["tracks"] if t.get("role") == "lead"][0]


class Ctx:
    def __init__(self, p, song):
        self.ppq = p["time"]["ppq"]
        m = p["time"]["meters"][0]
        self.num, den = m["numerator"], m["denominator"]
        self.beat = self.ppq * 4 // den
        self.bar = self.beat * self.num
        self.chords = sorted(p["chords"], key=lambda c: c["start"])
        k = p["key"]
        self.scale = {(k["tonic"] + i) % 12 for i in MODES[k["scale"]]}
        self.scale_list = sorted((k["tonic"] + i) % 12 for i in MODES[k["scale"]])
        self.tonic = k["tonic"]
        self.low, self.high = register_of(song)
        self.sections = p["sections"]

    def chord_at(self, t):  # same rule as fit.py (last chord whose span holds t)
        cur = None
        for c in self.chords:
            if c["start"] <= t < c["start"] + c["duration"]:
                cur = c
        return cur

    def strong(self, t):  # fit.py rule
        pos = t % self.bar
        return pos == 0 or (self.num == 4 and pos == 2 * self.ppq)

    def chord_tone(self, t, pitch):
        c = self.chord_at(t)
        return c is not None and pitch % 12 in c["pitchClasses"]


# ---------------------------------------------------------------- metrics
def strong_ct(ctx, notes):
    s = [n for n in notes if ctx.strong(n[1])]
    return sum(ctx.chord_tone(n[1], n[3]) for n in s) / len(s) if s else None


def analyze(exe, path):
    a = run([exe, "analyze", path])
    m = json.loads(a.stdout)["metrics"]
    return {k: m[k].get("value") for k in METRICS}


def intervals(notes):
    return [b[3] - a[3] for a, b in zip(notes, notes[1:])]


def motif_recurrence_py(notes):  # mirror of analysis.cpp, for checking only
    iv = intervals(notes)
    grams = {}
    for i in range(len(iv) - 3):
        g = tuple(iv[i:i + 4])
        grams[g] = grams.get(g, 0) + 1
    tot = sum(grams.values())
    return sum(n for n in grams.values() if n > 1) / tot if tot else 0.0


def contains(seq, sub):
    n = len(sub)
    return any(tuple(seq[i:i + n]) == tuple(sub) for i in range(len(seq) - n + 1))


def design_recurrence(notes, statements):
    """Share of lead notes inside a statement (>= 3 notes) whose semitone interval sequence occurs contiguously inside
    the interval sequence of an earlier statement."""
    idx = {id(n): i for i, n in enumerate(notes)}
    sts = sorted([s for s in statements if len(s) >= 3], key=lambda s: s[0][1])
    seen, count = [], 0
    for s in sts:
        iv = intervals(s)
        if any(contains(e, iv) for e in seen):
            count += len(s)
        seen.append(iv)
    return count / len(notes) if notes else 0.0


def repetition_guards(ctx, notes):
    """Longest exactly repeated span (pitch intervals + inter-onset intervals + durations, two non-overlapping
    occurrences), in notes and bars; share of bars (with notes) that copy an earlier bar exactly (same pitches, onsets
    within the bar, durations); longest run of consecutive bars that copy the bar before."""
    toks = [(b[3] - a[3], b[1] - a[1], a[2]) for a, b in zip(notes, notes[1:])]
    n = len(toks)
    best, best_i = 0, 0
    # longest repeated non-overlapping substring, O(n^2) DP (n ~ 400)
    prev = [0] * (n + 1)
    for i in range(1, n + 1):
        cur = [0] * (n + 1)
        for j in range(i + 1, n + 1):
            if toks[i - 1] == toks[j - 1] and prev[j - 1] < j - i:
                cur[j] = prev[j - 1] + 1
                if cur[j] > best:
                    best, best_i = cur[j], i
        prev = cur
    span_bars = 0.0
    if best:
        first, last = notes[best_i - best], notes[best_i]
        span_bars = (last[1] + last[2] - first[1]) / ctx.bar
    bars = {}
    for x in notes:
        bars.setdefault(x[1] // ctx.bar, []).append((x[1] % ctx.bar, x[2], x[3]))
    keys = sorted(bars)
    seen, copies = set(), 0
    run_len, longest_run = 0, 0
    for i, b in enumerate(keys):
        sig = tuple(bars[b])
        if sig in seen:
            copies += 1
        seen.add(sig)
        if i and keys[i - 1] == b - 1 and tuple(bars[b - 1]) == sig:
            run_len += 1
            longest_run = max(longest_run, run_len)
        else:
            run_len = 0
    return {"longest_repeat_notes": best + 1 if best else 0, "longest_repeat_bars": round(span_bars, 2),
            "bar_copy_share": copies / len(keys) if keys else 0.0, "longest_consecutive_bar_copies": longest_run}


# ---------------------------------------------------------------- sentence segmentation
def sentences(ctx, notes, unit_bars):
    """The engine realises one 4u-bar sentence after another from each lead section's first bar (truncated at the
    section end). Returns per sentence: section type, start bar, length in bars and the notes of each unit."""
    out = []
    starts = {n[1] // ctx.bar for n in notes}
    for s in ctx.sections:
        if not any(s["startBar"] <= b < s["startBar"] + s["bars"] for b in starts):
            continue
        for b0 in range(s["startBar"], s["startBar"] + s["bars"], 4 * unit_bars):
            length = min(4 * unit_bars, s["startBar"] + s["bars"] - b0)
            t0 = b0 * ctx.bar
            u = unit_bars * ctx.bar

            def seg(a, b, cap=length * ctx.bar):  # never past the sentence (a short section ends it early)
                return [n for n in notes if t0 + a <= n[1] < t0 + min(b, cap)]
            out.append({"type": s["type"], "label": s["label"], "bar": b0, "bars": length, "t0": t0, "u": u,
                        "BI": seg(0, u), "REP": seg(u, 2 * u), "F1": seg(2 * u, 2 * u + u // 2), "F2": seg(2 * u + u // 2, 3 * u),
                        "APP": seg(3 * u, 4 * u - ctx.bar), "CAD": seg(4 * u - ctx.bar, 4 * u)})
    return out


# ---------------------------------------------------------------- shifts
def deg_of(ctx, pitch):
    """(octave-aware scale index, chromatic remainder)."""
    pc = pitch % 12
    rel = [x for x in ctx.scale_list]
    base = max([x for x in rel if x <= pc], default=None)
    if base is None:
        base = rel[-1] - 12
    i = rel.index(base % 12)
    octave = (pitch - pc) // 12 + (-1 if base < 0 else 0)
    return octave * 7 + i, pc - base


def pitch_of(ctx, deg, rem):
    octave, i = divmod(deg, 7)
    return octave * 12 + ctx.scale_list[i] + rem


def transpose(ctx, cell, t, mode):
    if mode == "exact":
        return [n[3] + t for n in cell]
    return [pitch_of(ctx, *(lambda d: (d[0] + t, d[1]))(deg_of(ctx, n[3]))) for n in cell]


def best_shift(ctx, cell, onsets, mode, prefer=None, avoid=None):
    """Whole-statement shift for a cell placed at `onsets`: exact = semitones in -12..12 keeping every note in the scale;
    diatonic = scale steps in -3..3. All notes inside the register. Most strong-beat chord tones, then (if `prefer`
    is given) closest to `prefer`, then smallest |shift|, downwards first. Returns (shift, pitches)."""
    if mode == "hybrid":
        # exact transposition when it reaches the best diatonic chord-tone count, else the diatonic shift
        te, pe = best_shift(ctx, cell, onsets, "exact", avoid=avoid)
        td, pd = best_shift(ctx, cell, onsets, "diatonic", avoid=avoid)
        he = sum(ctx.strong(o) and ctx.chord_tone(o, p) for o, p in zip(onsets, pe))
        hd = sum(ctx.strong(o) and ctx.chord_tone(o, p) for o, p in zip(onsets, pd))
        return (te, pe) if he >= hd else (td, pd)
    rng = range(-12, 13) if mode == "exact" else range(-3, 4)
    best = None
    for t in rng:
        ps = transpose(ctx, cell, t, mode)
        if any(p < ctx.low or p > ctx.high for p in ps):
            continue
        if mode == "exact" and any(p % 12 not in ctx.scale for p in ps) and t != 0:
            continue
        if avoid is not None and ps == avoid:  # a fragment never repeats the previous fragment verbatim (no bar loop)
            continue
        hits = sum(ctx.strong(o) and ctx.chord_tone(o, p) for o, p in zip(onsets, ps))
        key = (-hits, abs(t - prefer) if prefer is not None else 0, abs(t), t > 0)
        if best is None or key < best[0]:
            best = (key, t, ps)
    if best is None:
        return 0, [n[3] for n in cell]
    return best[1], best[2]


def place(ctx, cell, rel0, t_at, mode, prefer=None, end=None):
    """Place `cell` (notes with onsets relative to rel0) starting at tick t_at, clipped at `end`, shifted for chords."""
    notes = []
    for n in cell:
        o = t_at + n[1] - rel0
        if end is not None and o >= end:
            break
        d = n[2] if end is None else min(n[2], end - o)
        notes.append([None, o, d, n[3], n[4]] + list(n[5:]))
    onsets = [x[1] for x in notes]
    t, ps = best_shift(ctx, notes, onsets, mode, prefer)
    for x, p in zip(notes, ps):
        x[3] = p
    return t, notes


def snap_strong(ctx, notes):
    """Plain note-level snap of every strong-beat note to the nearest chord tone in the register (for D-after)."""
    for n in notes:
        if ctx.strong(n[1]) and not ctx.chord_tone(n[1], n[3]):
            c = ctx.chord_at(n[1])
            if not c:
                continue
            cands = [n[3] + d for d in range(-5, 6) if ctx.low <= n[3] + d <= ctx.high and (n[3] + d) % 12 in c["pitchClasses"]]
            if cands:
                n[3] = min(cands, key=lambda q: (abs(q - n[3]), q))


def fit_cell(ctx, cell):
    """Chord-aware material (D): strong-beat notes of the cell moved to the nearest chord tone of the chord they sit on
    (in scale, register); weak notes kept. The cell is then repeated with whole-statement shifts only."""
    out = [list(n) for n in cell]
    snap_strong(ctx, out)
    return out


def cadence_fix(ctx, notes_before, cad_note):
    """Engine rule: before an authentic cadence the preceding note becomes the scale step above or below the goal."""
    if not notes_before or cad_note is None:
        return
    goal = cad_note[3]
    cands = sorted(p for p in range(ctx.low, ctx.high + 1) if p % 12 in ctx.scale)
    if goal not in cands:
        return
    i = cands.index(goal)
    pn = notes_before[-1]
    opts = [cands[j] for j in (i + 1, i - 1) if 0 <= j < len(cands)]
    pn[3] = min(opts, key=lambda q: abs(q - pn[3]))


# ---------------------------------------------------------------- variants
VARIANTS = {
    # name: (reuse presentation scope or None, fragment continuation, third fragment instead of approach line, fit, source)
    "B": (None, True, False, "shift", "on"),
    "Bplus": (None, True, True, "shift", "on"),
    "A": ("type", False, False, "shift", "on"),
    "A-sec": ("label", False, False, "shift", "on"),
    "C": ("type", True, True, "shift", "on"),
    "C-sec": ("label", True, True, "shift", "on"),
    "D": ("type", True, True, "fitcell", "off"),
    "Dafter": ("type", True, True, "after", "off"),
    "Cafter-sec": ("label", True, True, "after", "off"),
    "J": ("type", True, True, "joint", "off"),
    "J-sec": ("label", True, True, "joint", "off"),
    "J2": ("type", True, False, "joint", "off"),
}


def clip(cell, r0, start, end):
    out = []
    for n in cell:
        o = start + n[1] - r0
        if o >= end:
            break
        out.append([None, o, min(n[2], end - o), n[3], n[4]] + list(n[5:]))
    return out


def joint_fit(ctx, cell, r0, placements, rounds=2):
    """Engine D8 machinery widened to every statement of the material: each statement first takes one exact
    (scale-keeping) transposition, then every cell note j takes one semitone change d (|d| <= 5, register) shared by all
    statements, chosen for the most strong-beat chord tones over all statements holding note j (ties: fewer
    out-of-scale non-chord tones, then fewer steps turned into leaps, then the smallest |d|, down first). Every
    statement therefore has the same semitone intervals (exact restatements). Returns placed statements."""
    cell = [list(n) for n in cell]
    shifts = [0] * len(placements)
    for _ in range(rounds):
        # shifts on the current cell
        for i, (s, e, pref) in enumerate(placements):
            st = clip(cell, r0, s, e)
            prefer = None if pref is None else shifts[pref[0]] + pref[1]
            shifts[i], _ = best_shift(ctx, st, [x[1] for x in st], "exact", prefer)
        sts = [clip(cell, r0, s, e) for (s, e, _) in placements]
        for st, t in zip(sts, shifts):
            for x in st:
                x[3] += t
        deltas = [0] * len(cell)
        for j in range(len(cell)):
            best = None
            for m in range(6):
                for d in ((0,) if m == 0 else (-m, m)):
                    hits = outs = leaps = 0
                    ok = True
                    for st in sts:
                        if j >= len(st):
                            continue
                        q = st[j][3] + d
                        if q < ctx.low or q > ctx.high:
                            ok = False
                            break
                        ct = ctx.chord_tone(st[j][1], q)
                        hits += ctx.strong(st[j][1]) and ct
                        outs += (q % 12 not in ctx.scale) and not ct
                        if j > 0 and abs(st[j][3] - st[j - 1][3]) <= 2 and abs(q - (st[j - 1][3] + deltas[j - 1])) > 2:
                            leaps += 1
                        if j + 1 < len(st) and abs(st[j + 1][3] - st[j][3]) <= 2 and abs(st[j + 1][3] - q) > 2:
                            leaps += 1
                    if not ok:
                        continue
                    key = (-hits, outs, leaps, abs(d), d > 0)
                    if best is None or key < best[0]:
                        best = (key, d)
            deltas[j] = best[1] if best else 0
        for n, d in zip(cell, deltas):
            n[3] += d
    out = []
    for (s, e, _), t in zip(placements, shifts):
        st = clip(cell, r0, s, e)
        for x in st:
            x[3] += t
        out.append(st)
    return cell, out


def build(ctx, sents, variant, mode):
    """Rewrite the lead per sentence. Returns (notes, statements)."""
    scope, frag_cont, plus, fit, _ = VARIANTS[variant]
    half_step = -1 if mode == "diatonic" else -2
    if mode == "hybrid":
        half_step = None
    groups = {}
    for i, s in enumerate(sents):
        groups.setdefault(s[scope] if scope else i, []).append(i)
    plan = {}  # sentence index -> list of (kind, start, end, prefer)
    for key, idx in groups.items():
        ref = sents[idx[0]]
        cell = [list(n) for n in ref["BI"]]
        r0 = ref["t0"]
        if fit == "fitcell":
            cell = fit_cell(ctx, cell)
        placements, owners = [], []
        for i in idx:
            s = sents[i]
            t0, u = s["t0"], s["u"]
            end = t0 + s["bars"] * ctx.bar
            half = u // 2
            if scope:
                placements.append((t0, min(t0 + u, end), None)); owners.append((i, "BI"))
                if end > t0 + u:
                    placements.append((t0 + u, min(t0 + 2 * u, end), None)); owners.append((i, "REP"))
            if frag_cont and end > t0 + 2 * u:
                k1 = len(placements)
                placements.append((t0 + 2 * u, t0 + 2 * u + half, None)); owners.append((i, "F1"))
                placements.append((t0 + 2 * u + half, t0 + 3 * u, None if half_step is None else (k1, half_step))); owners.append((i, "F2"))
                app_end = t0 + 4 * u - ctx.bar
                if plus and app_end > t0 + 3 * u:
                    placements.append((t0 + 3 * u, app_end, None if half_step is None else (k1 + 1, half_step))); owners.append((i, "F3"))
        if not placements:
            continue
        # fragment statements use the first half of the cell
        if fit == "joint":
            _, placed = joint_fit(ctx, cell, r0, [(s_, (e_ if o[1] in ("BI", "REP") else min(e_, s_ + sents[o[0]]["u"] // 2)), p) for (s_, e_, p), o in zip(placements, owners)])
        else:
            placed, shifts = [], []
            for (s_, e_, p), o in zip(placements, owners):
                e2 = e_ if o[1] in ("BI", "REP") else min(e_, s_ + sents[o[0]]["u"] // 2)
                st = clip(cell, r0, s_, e2)
                prefer = None if p is None or half_step is None else shifts[p[0]] + p[1]
                avoid = None
                if o[1] in ("F2", "F3") and placed:
                    avoid = [x[3] for x in placed[-1]] if len(placed[-1]) == len(st) else None
                t, ps = best_shift(ctx, st, [x[1] for x in st], "exact" if fit == "after" else mode, prefer, avoid)
                for x, q in zip(st, ps):
                    x[3] = q
                shifts.append(t)
                placed.append(st)
        for st, (i, kind) in zip(placed, owners):
            plan.setdefault(i, {})[kind] = st
    notes, statements = [], []
    for i, s in enumerate(sents):
        t0, u = s["t0"], s["u"]
        end = t0 + s["bars"] * ctx.bar
        got = plan.get(i, {})
        bi = got.get("BI", [list(n) for n in s["BI"]])
        rep = got.get("REP", [list(n) for n in s["REP"]])
        if bi:
            bi[0][4] = 96
        for x in rep:
            x[4] = 84
        statements += [bi, rep]
        body = bi + rep
        if end <= t0 + 2 * u:
            notes += body
            continue
        if "F1" in got:
            body += got["F1"] + got["F2"]
            statements += [got["F1"], got["F2"]]
            if "F3" in got:
                body += got["F3"]
                statements.append(got["F3"])
            else:
                body += [list(n) for n in s["APP"]]
        else:
            f1, f2 = [list(n) for n in s["F1"]], [list(n) for n in s["F2"]]
            body += f1 + f2 + [list(n) for n in s["APP"]]
            statements += [f1, f2]
        cad = [list(n) for n in s["CAD"]]
        if cad and "F1" in got:
            goal_pc = cad[0][3] % 12
            prevp = body[-1][3] if body else cad[0][3]
            opts = [p for p in range(ctx.low, ctx.high + 1) if p % 12 == goal_pc]
            cad[0][3] = min(opts, key=lambda q: (abs(q - prevp), q))
            cadence_fix(ctx, body, cad[0])
        notes += body + cad
    if fit == "after":
        snap_strong(ctx, notes)
    notes.sort(key=lambda n: n[1])
    return notes, statements


def baseline_statements(sents):
    st = []
    for s in sents:
        st += [s["BI"], s["REP"], s["F1"], s["F2"]]
    return st


# ---------------------------------------------------------------- jobs
def compile_job(args):
    exe, out, song, snap, unit, seed = args
    params = {"chord_snap": snap} if unit is None else {"unit_bars": unit, "chord_snap": snap}
    tag = "phrase_sentence" + "".join(f"_{k}{v}" for k, v in params.items())
    d = os.path.join(out, "compile", tag)
    os.makedirs(d, exist_ok=True)
    base = os.path.join(d, f"{song}_s{seed}")
    open(base + ".mgl", "w", newline="\n", encoding="utf-8").write(make_plan(song, "phrase_sentence", params))
    rec = {"song": song, "snap": snap, "unit_bars": unit or 2, "seed": seed, "project": base + ".mgproj", "error": None}
    c = run([exe, "mgl", "compile", base + ".mgl", "--seed", str(seed), "--out", base + ".mid", "--project", base + ".mgproj"])
    if c.returncode or not os.path.exists(base + ".mgproj"):
        rec["error"] = (c.stderr.strip() or c.stdout.strip())[-300:]
        return rec
    KEPT.keep(base + ".mid", tag, song, seed, command=command_of(c.args), sources=[base + ".mgl", base + ".mgproj"])
    rec.update(analyze(exe, base + ".mgproj"))
    f = run([sys.executable, "-I", FIT, base + ".mgproj"])
    leads = [x for x in json.loads(f.stdout).values() if x["role"] == "lead"]
    sl = [x for x in leads if x["strong_beat_chord_tones"] is not None]
    rec["strong_ct"] = sum(x["strong_beat_chord_tones"] * x["notes"] for x in sl) / sum(x["notes"] for x in sl)
    p = load(base + ".mgproj")
    ctx = Ctx(p, song)
    notes = sorted(lead_of(p)["notes"], key=lambda n: n[1])
    sents = sentences(ctx, notes, rec["unit_bars"])
    rec["strong_ct_exact"] = strong_ct(ctx, notes)
    rec["motif_rec_py"] = motif_recurrence_py(notes)
    rec["design_recurrence"] = design_recurrence(notes, baseline_statements(sents))
    rec.update(repetition_guards(ctx, notes))
    rec["notes"] = len(notes)
    return rec


def variant_job(args):
    exe, out, rec_on, rec_off, variant, mode = args
    unit = rec_on["unit_bars"]
    src = rec_off if VARIANTS[variant][4] == "off" else rec_on
    p = load(src["project"])
    ctx = Ctx(p, src["song"])
    lead = lead_of(p)
    old = sorted(lead["notes"], key=lambda n: n[1])
    sents = sentences(ctx, old, unit)
    notes, statements = build(ctx, sents, variant, mode)
    nid = p["nextId"]
    for n in notes:
        if n[0] is None:
            n[0] = nid
            nid += 1
    ids = set()
    for n in notes:  # copies of a reused cell carry the source note's id: renumber duplicates
        if n[0] in ids:
            n[0] = nid
            nid += 1
        ids.add(n[0])
    p["nextId"] = nid
    lead["notes"] = notes
    d = os.path.join(out, "variants", f"{variant}_{mode}_u{unit}")
    os.makedirs(d, exist_ok=True)
    path = os.path.join(d, f"{src['song']}_s{src['seed']}.mgproj")
    save(p, path)
    KEPT.keep(path, f"{variant}_{mode}_u{unit}", src["song"], src["seed"])  # a project-only song (Python rewrite)
    rec = {"song": src["song"], "seed": src["seed"], "variant": variant, "mode": mode, "unit_bars": unit, "project": path, "error": None}
    try:
        rec.update(analyze(exe, path))
    except Exception as e:  # noqa: BLE001
        rec["error"] = f"analyze: {e}"
        return rec
    rec["strong_ct"] = strong_ct(ctx, notes)
    rec["motif_rec_py"] = motif_recurrence_py(notes)
    rec["design_recurrence"] = design_recurrence(notes, statements)
    rec.update(repetition_guards(ctx, notes))
    rec["notes"] = len(notes)
    return rec


def mean(xs):
    xs = [x for x in xs if x is not None]
    return sum(xs) / len(xs) if xs else None


def summarize(rs):
    per_song = [mean([r["strong_ct"] for r in rs if r["song"] == s]) for s in SONGS]
    keys = ["strong_ct", "melody.motif_recurrence", "melody.stepwise_ratio", "melody.interval_entropy", "design_recurrence",
            "longest_repeat_bars", "bar_copy_share"]
    o = {k: mean([r.get(k) for r in rs]) for k in keys}
    o["strong_ct_min_song"] = min(x for x in per_song if x is not None)
    o["motif_rec_min_run"] = min(r["melody.motif_recurrence"] for r in rs)
    o["longest_repeat_bars_max"] = max(r["longest_repeat_bars"] for r in rs)
    o["longest_consecutive_bar_copies_max"] = max(r["longest_consecutive_bar_copies"] for r in rs)
    o["runs"], o["errors"] = len(rs), sum(1 for r in rs if r.get("error"))
    return o


def main(exe, out, results):
    global KEPT
    os.makedirs(out, exist_ok=True)
    KEPT = Songs("mg621-sentence-lab")
    jobs = [(exe, out, s, snap, unit, seed) for unit in (None, 4) for snap in (0, 1) for s in SONGS for seed in SEEDS]
    with cf.ThreadPoolExecutor(max_workers=4) as ex:
        base = list(ex.map(compile_job, jobs))
    errs = [r for r in base if r["error"]]
    if errs:
        print("compile errors:", errs[:3])
        sys.exit(1)
    summary = {}
    print("| row | runs | strong CT mean | strong CT min song | motif rec. | stepwise | int. entropy | design rec. | longest repeat (bars, max) | bar copies | max consecutive copies |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")

    def line(name, s):
        print(f"| {name} | {s['runs']} | {s['strong_ct']:.3f} | {s['strong_ct_min_song']:.3f} | {s['melody.motif_recurrence']:.3f} | "
              f"{s['melody.stepwise_ratio']:.3f} | {s['melody.interval_entropy']:.3f} | {s['design_recurrence']:.3f} | "
              f"{s['longest_repeat_bars_max']:.1f} | {s['bar_copy_share']:.3f} | {s['longest_consecutive_bar_copies_max']} |")
    for unit in (2, 4):
        for snap in (0, 1):
            rs = [r for r in base if r["unit_bars"] == unit and r["snap"] == snap]
            name = f"engine unit_bars {unit} snap {snap}"
            summary[name] = summarize(rs)
            line(name, summary[name])
    on = {(r["song"], r["seed"]): r for r in base if r["unit_bars"] == 2 and r["snap"] == 1}
    off = {(r["song"], r["seed"]): r for r in base if r["unit_bars"] == 2 and r["snap"] == 0}
    variants = [("B", "exact"), ("B", "diatonic"), ("Bplus", "exact"), ("A", "exact"), ("A", "diatonic"), ("A-sec", "exact"),
                ("A-sec", "diatonic"), ("C", "exact"), ("C", "diatonic"), ("C-sec", "exact"), ("C-sec", "diatonic"), ("D", "exact"),
                ("D", "diatonic"), ("Dafter", "exact"), ("Cafter-sec", "exact"), ("J", "exact"), ("J-sec", "exact"), ("J2", "exact"),
                ("A", "hybrid"), ("A-sec", "hybrid"), ("B", "hybrid"), ("Bplus", "hybrid"), ("C", "hybrid"),
                ("C-sec", "hybrid")]
    vjobs = [(exe, out, on[k], off[k], v, m) for v, m in variants for k in sorted(on)]
    on4 = {(r["song"], r["seed"]): r for r in base if r["unit_bars"] == 4 and r["snap"] == 1}
    off4 = {(r["song"], r["seed"]): r for r in base if r["unit_bars"] == 4 and r["snap"] == 0}
    variants4 = [("B", "hybrid"), ("Bplus", "hybrid"), ("C", "hybrid"), ("C-sec", "hybrid")]
    vjobs += [(exe, out, on4[k], off4[k], v, m) for v, m in variants4 for k in sorted(on4)]
    with cf.ThreadPoolExecutor(max_workers=4) as ex:
        vr = list(ex.map(variant_job, vjobs))
    verrs = [r for r in vr if r["error"]]
    if verrs:
        print("variant errors:", verrs[:3])
    for v, m, u in [(v, m, 2) for v, m in variants] + [(v, m, 4) for v, m in variants4]:
        rs = [r for r in vr if r["variant"] == v and r["mode"] == m and r["unit_bars"] == u and not r["error"]]
        name = f"variant {v} ({m})" + (" unit_bars 4" if u == 4 else "")
        summary[name] = summarize(rs)
        line(name, summary[name])
    json.dump({"exe": exe, "exe_sha256": hashlib.sha256(open(exe, "rb").read()).hexdigest(), "summary": summary,
               "runs": [{k: v for k, v in r.items() if k != "project"} for r in base + vr]},
              open(results, "w", encoding="utf-8"), indent=1)


if __name__ == "__main__":
    main(*sys.argv[1:4])
