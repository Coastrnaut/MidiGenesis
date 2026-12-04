"""MG-658 (R6-251): independent derivation of the known answers of the expressive (MG-268) and groove (MG-264)
descriptor families for the fixtures under tests/fixtures/r6/hardening/.

The expected values are computed here from the documented formulas (the registry formula strings quoted below), not
from the C++ code, for the fixture subset used: one meter (4/4 unless stated), straight time (swing 0.5), a stepwise
tempo map in whole microseconds per quarter note (MIDI tempo). The C++ tests core.r6_metric_expressive_known_answers and core.r6_metric_groove_known_answers compare the
product's values with the `expect` objects written by this script (tolerance 1e-9).

Usage:
  python -I derive_known_answers.py --check FIXTURE.json   # recompute and compare; prints "known answers: OK"
  python -I derive_known_answers.py --write FIXTURE.json   # rewrite the expect objects (after an intended change)
"""
import json
import math
import sys
from pathlib import Path

DRUM_ROLES = {"drums", "percussion"}


class Song:
    def __init__(self, case):
        self.ppq = case.get("ppq", 480)
        # a tempo map stores MIDI tempo: whole microseconds per quarter note, round(60e6 / BPM); BPM = 60e6 / that
        tempos = sorted((t[0], float(t[1])) for t in case.get("tempos", [[0, 120.0]]))
        if tempos[0][0] != 0:
            tempos.insert(0, (0, 120.0))
        self.tempos = [(t, 60e6 / round(60e6 / b)) for t, b in tempos]
        meters = case.get("meters", [[0, 4, 4]])
        if len(meters) != 1 or meters[0][0] != 0:
            raise SystemExit(f"{case['name']}: the derivation supports one meter from bar 0")
        self.num, self.den = meters[0][1], meters[0][2]
        self.bar_ticks = self.ppq * 4 * self.num // self.den
        self.tracks = []
        for t in case["tracks"]:
            notes = [dict(start=n[0], dur=n[1], pitch=n[2], vel=n[3]) for n in t["notes"]]
            self.tracks.append(dict(name=t["name"], role=t["role"], channel=t.get("channel", 0), notes=notes))

    # tempo map: BPM in effect at a tick, seconds of a tick (stepwise tempo)
    def bpm_at(self, tick):
        bpm = self.tempos[0][1]
        for t, b in self.tempos:
            if t <= tick:
                bpm = b
        return bpm

    def seconds(self, tick):
        s, prev_t, prev_b = 0.0, 0, self.tempos[0][1]
        for t, b in self.tempos[1:]:
            if t >= tick:
                break
            s += (t - prev_t) / self.ppq * 60.0 / prev_b
            prev_t, prev_b = t, b
        return s + (tick - prev_t) / self.ppq * 60.0 / prev_b

    def pitched(self, t):
        return t["role"] not in DRUM_ROLES

    def drum(self, t):
        return t["role"] in DRUM_ROLES or t["channel"] == 9

    # sixteenth grid (straight): global slot = floor(tick / unit + 0.5); position in bar = slot mod slots per bar
    def slot(self, tick):
        return math.floor(tick / (self.ppq / 4) + 0.5)

    def slots_per_bar(self):
        return self.num * 16 // self.den

    def melody_line(self):
        """Lead-role tracks (the fixtures always have one); top note per onset, onset order."""
        top = {}
        for t in self.tracks:
            if t["role"] != "lead":
                continue
            for n in t["notes"]:
                if n["start"] not in top or n["pitch"] > top[n["start"]]["pitch"]:
                    top[n["start"]] = n
        return [top[k] for k in sorted(top)]


def known(raw):
    return {"raw": raw}


def unknown(reason):
    return {"unknown": reason}


def pearson(xs, ys):
    mx, my = sum(xs) / len(xs), sum(ys) / len(ys)
    sxy = sum((x - mx) * (y - my) for x, y in zip(xs, ys))
    sxx = sum((x - mx) ** 2 for x in xs)
    syy = sum((y - my) ** 2 for y in ys)
    return sxy, sxx, syy


def expressive(s):
    out = {}
    const = "constant velocity"
    # velocity_contour_correlation: Pearson(pitch, velocity) over the melody-line notes
    line = [n for n in s.melody_line() if n["dur"] > 0]
    if len(line) < 3:
        out["expressive.velocity_contour_correlation"] = unknown("fewer than 3 melody notes")
    elif len({n["vel"] for n in line}) == 1:
        out["expressive.velocity_contour_correlation"] = unknown(const)
    elif len({n["pitch"] for n in line}) == 1:
        out["expressive.velocity_contour_correlation"] = unknown("constant pitch")
    else:
        sxy, sxx, syy = pearson([n["pitch"] for n in line], [n["vel"] for n in line])
        out["expressive.velocity_contour_correlation"] = known(sxy / math.sqrt(sxx * syy))
    # dynamic_range: per bar of the onset, mean velocity of pitched notes; raw = max - min over bars
    bars, vels = {}, []
    for t in s.tracks:
        if not s.pitched(t):
            continue
        for n in t["notes"]:
            if n["dur"] <= 0:
                continue
            bars.setdefault(max(0, n["start"]) // s.bar_ticks, []).append(n["vel"])
            vels.append(n["vel"])
    if len(bars) < 2:
        out["expressive.dynamic_range"] = unknown("fewer than 2 bars with pitched notes")
    elif len(set(vels)) == 1:
        out["expressive.dynamic_range"] = unknown(const)
    else:
        means = [sum(v) / len(v) for v in bars.values()]
        out["expressive.dynamic_range"] = known(max(means) - min(means))
    # articulation_ratio: per pitched track, notes with a later distinct onset: min(1, duration / (next onset - start))
    ratios = []
    for t in s.tracks:
        if not s.pitched(t):
            continue
        onsets = sorted({n["start"] for n in t["notes"] if n["dur"] > 0})
        for n in t["notes"]:
            if n["dur"] <= 0:
                continue
            later = [o for o in onsets if o > n["start"]]
            if later:
                ratios.append(min(1.0, n["dur"] / (later[0] - n["start"])))
    out["expressive.articulation_ratio"] = known(sum(ratios) / len(ratios)) if ratios else unknown(
        "no pitched note with a later onset")
    # tempo_deviation: tick-weighted mean |BPM - mean| / mean over [0, E)
    ends = [n["start"] + n["dur"] for t in s.tracks for n in t["notes"] if n["dur"] > 0]
    if not ends or max(ends) <= 0:
        out["expressive.tempo_deviation"] = unknown("no note")
    else:
        e = max(ends)
        cuts = sorted({0, e} | {t for t, _ in s.tempos if 0 < t < e})
        seg = [(b - a, s.bpm_at(a)) for a, b in zip(cuts, cuts[1:])]
        mean = sum(length * bpm for length, bpm in seg) / e
        out["expressive.tempo_deviation"] = known(sum(length * abs(bpm - mean) for length, bpm in seg) / e / mean)
    # phrase_end_lengthening: melody phrases split by rests of at least one beat; phrases with >= 3 notes:
    # last duration / mean duration of the other notes; raw = mean
    phrases, max_end = [], 0
    beat = s.ppq * 4 // s.den
    for n in line:
        if phrases and n["start"] - max_end >= beat:
            phrases.append([])
        if not phrases:
            phrases.append([])
        max_end = n["start"] + n["dur"] if not phrases[-1] else max(max_end, n["start"] + n["dur"])
        phrases[-1].append(n)
    vals = []
    for ph in phrases:
        if len(ph) >= 3:
            others = sum(n["dur"] for n in ph[:-1]) / (len(ph) - 1)
            vals.append(ph[-1]["dur"] / others)
    out["expressive.phrase_end_lengthening"] = known(sum(vals) / len(vals)) if vals else unknown(
        "no melody phrase with at least 3 notes")
    # accent_consistency: positions (num, den, slot in bar) with >= 2 notes (all tracks); 1 - SS_within / SS_total
    pos = {}
    for t in s.tracks:
        for n in t["notes"]:
            if n["dur"] > 0:
                pos.setdefault(s.slot(n["start"]) % s.slots_per_bar(), []).append(n["vel"])
    groups = [v for v in pos.values() if len(v) >= 2]
    allv = [x for g in groups for x in g]
    if not allv:
        out["expressive.accent_consistency"] = unknown("no bar position with 2 or more notes")
    elif len(set(allv)) == 1:
        out["expressive.accent_consistency"] = unknown(const)
    else:
        within = sum(sum((x - sum(g) / len(g)) ** 2 for x in g) for g in groups)
        m = sum(allv) / len(allv)
        total = sum((x - m) ** 2 for x in allv)
        out["expressive.accent_consistency"] = known(1.0 - within / total)
    return out


def groove(s):
    out = {}
    tol = s.ppq // 8  # a thirty-second note, inclusive
    parts = [t for t in s.tracks if any(n["dur"] > 0 for n in t["notes"])]
    # kick_bass_alignment
    k = {n["start"] for t in parts if s.drum(t) for n in t["notes"] if n["dur"] > 0 and n["pitch"] in (35, 36)}
    b = {n["start"] for t in parts if t["role"] == "bass" for n in t["notes"] if n["dur"] > 0}
    if not k:
        out["groove.kick_bass_alignment"] = unknown("no kick")
    elif not b:
        out["groove.kick_bass_alignment"] = unknown("no Bass-role track onset")
    else:
        mk = sum(1 for x in k if any(abs(x - y) <= tol for y in b))
        mb = sum(1 for x in b if any(abs(x - y) <= tol for y in k))
        out["groove.kick_bass_alignment"] = known((mk + mb) / (len(k) + len(b)))
    rest = ["groove.complementary_coverage", "groove.accent_agreement", "groove.onset_collision_density", "groove.timing_deviation"]
    if len(parts) < 2:
        for m in rest:
            out[m] = unknown("fewer than two parts")
        return out
    slots = [{s.slot(n["start"]) for n in t["notes"] if n["dur"] > 0} for t in parts]
    count = {}
    for st in slots:
        for x in st:
            count[x] = count.get(x, 0) + 1
    busiest = max(len(st) for st in slots)
    # complementary_coverage: (|union| - max |S_p|) / (U - max |S_p|), U = slots of bars 0..last onset bar
    last_bar = max(x // s.slots_per_bar() for x in count)
    universe = (last_bar + 1) * s.slots_per_bar()
    denom = universe - busiest
    out["groove.complementary_coverage"] = known((len(count) - busiest) / denom) if denom > 0 else unknown(
        "the busiest part occupies every grid slot")
    # accent_agreement: per part, per position in bar: mean over grid onsets of the loudest velocity there;
    # mean Pearson over part pairs sharing >= 3 positions with variance on both sides
    profiles = []
    for t in parts:
        loud = {}
        for n in t["notes"]:
            if n["dur"] > 0:
                g = s.slot(n["start"])
                loud[g] = max(loud.get(g, 0), n["vel"])
        acc = {}
        for g, v in loud.items():
            acc.setdefault(g % s.slots_per_bar(), []).append(v)
        profiles.append({p: sum(v) / len(v) for p, v in acc.items()})
    rs = []
    for i in range(len(profiles)):
        for j in range(i + 1, len(profiles)):
            keys = sorted(set(profiles[i]) & set(profiles[j]))
            if len(keys) < 3:
                continue
            sxy, sxx, syy = pearson([profiles[i][q] for q in keys], [profiles[j][q] for q in keys])
            if sxx <= 1e-12 or syy <= 1e-12:
                continue
            rs.append(sxy / math.sqrt(sxx * syy))
    out["groove.accent_agreement"] = known(sum(rs) / len(rs)) if rs else unknown("no pair of parts")
    # onset_collision_density: slots with onsets of >= 2 parts / slots with any onset
    out["groove.onset_collision_density"] = known(sum(1 for v in count.values() if v >= 2) / len(count))
    # timing_deviation: part pairs i < j, each distinct onset of i paired with the nearest onset of j within tol
    # (earlier on ties); mean |time(a) - time(b)| in milliseconds from the tempo map
    ons = [sorted({n["start"] for n in t["notes"] if n["dur"] > 0}) for t in parts]
    total, matches = 0.0, 0
    for i in range(len(ons)):
        for j in range(i + 1, len(ons)):
            for a in ons[i]:
                cands = [x for x in ons[j] if abs(x - a) <= tol]
                if not cands:
                    continue
                best = min(cands, key=lambda x: (abs(x - a), x))
                total += abs(s.seconds(a) - s.seconds(best)) * 1000.0
                matches += 1
    out["groove.timing_deviation"] = known(total / matches) if matches else unknown("no pair of near-coincident onsets")
    return out


FAMILIES = {"expressive": expressive, "groove": groove}


def derive(doc):
    fn = FAMILIES[doc["family"]]
    return {c["name"]: fn(Song(c)) for c in doc["cases"]}


def same(a, b):
    if set(a) != set(b):
        return False
    for k in a:
        if "raw" in a[k] or "raw" in b[k]:
            if "raw" not in a[k] or "raw" not in b[k] or abs(a[k]["raw"] - b[k]["raw"]) > 1e-12:
                return False
        elif a[k].get("unknown") != b[k].get("unknown"):
            return False
    return True


def main(argv):
    if len(argv) != 3 or argv[1] not in ("--check", "--write"):
        print(__doc__)
        return 2
    path = Path(argv[2])
    doc = json.loads(path.read_text(encoding="utf-8"))
    got = derive(doc)
    if argv[1] == "--write":
        for c in doc["cases"]:
            c["expect"] = got[c["name"]]
        path.write_text(json.dumps(doc, indent=2) + "\n", encoding="utf-8", newline="\n")
        print(f"known answers: wrote {len(doc['cases'])} cases")
        return 0
    bad = [c["name"] for c in doc["cases"] if not same(c["expect"], got[c["name"]])]
    for name in bad:
        print(f"DIFF {name}: fixture {json.dumps(next(c for c in doc['cases'] if c['name'] == name)['expect'])} derived {json.dumps(got[name])}")
    if bad:
        return 1
    print(f"known answers: OK family={doc['family']} cases={len(doc['cases'])}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
