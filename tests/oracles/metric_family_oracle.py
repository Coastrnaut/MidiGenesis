#!/usr/bin/env python3
"""Independent stdlib oracle for the round-2 metric families (MG-258 pitch, MG-259 interval, MG-260 harmony.ext,
MG-261 voice, MG-262 tension, MG-263 rhythm.ext, MG-264 groove, MG-265 texture, MG-266 form, MG-267 development, MG-268 expressive,
MG-269 audio: analytic WAVs written here and each fixture's 16-bit preview, recomputed from the int16 samples;
MG-270 diversity: fingerprints, similarities, duplicates, nearest neighbours and coverage of `metric_tool diversity`;
MG-271 adherence: items, categories and regions of `metric_tool adherence` on three fixtures;
MG-272 localization: bar and track slices of pitch metrics from `metric_tool localize`).

Runs `metric_tool dump <fixture>` (C++), which prints the fixture's notes and the C++ extended metric
values as JSON, recomputes every covered metric here from the notes alone with an independent
implementation of the documented formulas, and compares raw values (abs tol 1e-9) and unknown flags.
Usage: metric_family_oracle.py <metric_tool> [--program NAME] [fixture ...]
"""
import bisect
import itertools
import json
import math
import subprocess
import sys
from collections import Counter, defaultdict

DRUM_ROLES = {"drums", "percussion"}


def entropy(counter):
    tot = sum(counter.values())
    if tot <= 0:
        return 0.0
    return -sum((v / tot) * math.log2(v / tot) for v in counter.values() if v > 0)


def cond_entropy(pairs):
    """H(next | prev) = H(prev, next) - H(prev) over a list of (prev, next) pairs."""
    return entropy(Counter(pairs)) - entropy(Counter(p for p, _ in pairs))


def skyline(notes):
    top = {}
    for n in notes:
        if n["start"] not in top or n["pitch"] > top[n["start"]]["pitch"]:
            top[n["start"]] = n
    return [top[k] for k in sorted(top)]


def jsd(p, q):
    keys = set(p) | set(q)
    sp, sq = sum(p.values()), sum(q.values())
    total = 0.0
    for k in keys:
        a, b = p.get(k, 0) / sp, q.get(k, 0) / sq
        m = (a + b) / 2
        if a > 0:
            total += 0.5 * a * math.log2(a / m)
        if b > 0:
            total += 0.5 * b * math.log2(b / m)
    return total


def pitch_family(doc):
    tracks = [t for t in doc["tracks"] if t["role"] not in DRUM_ROLES]
    notes = [n for t in tracks for n in t["notes"]]
    out = {}
    if not notes:
        for k in ("range_semitones", "class_entropy_weighted", "unique_count", "class_transition_entropy", "repeated_ratio", "register_shift_jsd"):
            out["pitch." + k] = None
        return out
    pitches = [n["pitch"] for n in notes]
    out["pitch.range_semitones"] = float(max(pitches) - min(pitches))
    w = Counter()
    for n in notes:
        w[n["pitch"] % 12] += n["duration"]
    out["pitch.class_entropy_weighted"] = entropy(w)
    out["pitch.unique_count"] = float(len(set(pitches)))
    pairs = []
    for t in tracks:
        line = skyline(t["notes"])
        pairs += [(a["pitch"], b["pitch"]) for a, b in zip(line, line[1:])]
    if pairs:
        out["pitch.class_transition_entropy"] = cond_entropy([(a % 12, b % 12) for a, b in pairs])
        out["pitch.repeated_ratio"] = sum(1 for a, b in pairs if a == b) / len(pairs)
    else:
        out["pitch.class_transition_entropy"] = None
        out["pitch.repeated_ratio"] = None
    hists = []
    for s in doc["sections"]:
        h = Counter()
        for n in notes:
            if s["start_tick"] <= n["start"] < s["end_tick"]:
                h[n["pitch"] // 12] += n["duration"]
        if sum(h.values()) > 0:
            hists.append(h)
    if len(hists) >= 2:
        out["pitch.register_shift_jsd"] = sum(jsd(a, b) for a, b in zip(hists, hists[1:])) / (len(hists) - 1)
    else:
        out["pitch.register_shift_jsd"] = None
    return out


def melody_line(doc):
    best, best_mean = None, -1.0
    for t in doc["tracks"]:
        if t["role"] in DRUM_ROLES or not t["notes"]:
            continue
        if t["role"] == "lead":
            best = t
            break
        m = sum(n["pitch"] for n in t["notes"]) / len(t["notes"])
        if m > best_mean:
            best, best_mean = t, m
    return skyline(best["notes"]) if best else []


def longest_repeat(seq):
    """Binary search on length L; a repeat of length L exists iff some L-gram occurs at two starts >= L apart."""
    def exists(L):
        first = {}
        for i in range(len(seq) - L + 1):
            g = tuple(seq[i:i + L])
            if g in first:
                if i - first[g] >= L:
                    return True
            else:
                first[g] = i
        return False
    lo, hi = 0, len(seq) // 2
    while lo < hi:
        mid = (lo + hi + 1) // 2
        if exists(mid):
            lo = mid
        else:
            hi = mid - 1
    return lo


def interval_family(doc):
    line = melody_line(doc)
    iv = [b["pitch"] - a["pitch"] for a, b in zip(line, line[1:])]
    out = {}
    out["interval.mean_abs"] = sum(abs(x) for x in iv) / len(iv) if iv else None
    out["interval.leap_ratio"] = sum(1 for x in iv if abs(x) >= 5) / len(iv) if iv else None
    d = [1 if x > 0 else -1 for x in iv if x != 0]
    out["interval.contour_reversal_rate"] = sum(1 for a, b in zip(d, d[1:]) if a != b) / (len(d) - 1) if len(d) >= 2 else None
    out["interval.longest_repeat"] = float(longest_repeat(iv[:4096])) if len(iv) >= 2 else None
    leaps = filled = 0
    for k in range(len(iv) - 1):
        if abs(iv[k]) < 5:
            continue
        leaps += 1
        s = 1 if iv[k] > 0 else -1
        cum = 0
        for x in iv[k + 1:k + 4]:
            cum -= s * x
            if 2 * cum >= abs(iv[k]):
                filled += 1
                break
    out["interval.gap_fill"] = filled / leaps if leaps else None
    clamp = [max(-12, min(12, x)) for x in iv]
    out["interval.transition_entropy"] = cond_entropy(list(zip(clamp, clamp[1:]))) if len(iv) >= 2 else None
    return out


def harmonic_family(doc):
    """MG-260 harmony.ext recomputed from the dumped chord map (no declared tensions in the reference fixtures)."""
    chords = doc["chords"]
    out = {}
    ids = ["harmony.chord_tone_duration", "harmony.accented_nct_resolution", "harmony.change_rate",
           "harmony.common_tone_retention", "harmony.progression_entropy", "harmony.cadence_coverage"]
    if not chords:
        return {k: None for k in ids}

    def chord_at(t):
        found = None
        for ch in chords:
            if ch["start"] <= t < ch["start"] + ch["duration"]:
                found = ch
        return found

    def is_ct(pitch, ch):
        return pitch % 12 in {p % 12 for p in ch["pitch_classes"]}

    tot = ct = 0
    for t in doc["tracks"]:
        if t["role"] in DRUM_ROLES:
            continue
        for n in t["notes"]:
            for ch in chords:
                a, b = max(n["start"], ch["start"]), min(n["start"] + n["duration"], ch["start"] + ch["duration"])
                if b > a:
                    tot += b - a
                    if is_ct(n["pitch"], ch):
                        ct += b - a
    out[ids[0]] = ct / tot if tot > 0 else None

    line = melody_line(doc)
    beat = doc["ticks_per_beat"]
    ncts = res = 0
    for x, y in zip(line, line[1:]):
        if x["start"] % beat:
            continue
        ch = chord_at(x["start"])
        if ch is None or is_ct(x["pitch"], ch):
            continue
        ncts += 1
        ny = chord_at(y["start"])
        if 1 <= abs(y["pitch"] - x["pitch"]) <= 2 and ny is not None and is_ct(y["pitch"], ny):
            res += 1
    out[ids[1]] = res / ncts if ncts else None

    merged = []
    for ch in sorted((c for c in chords if c["duration"] > 0), key=lambda c: c["start"]):
        key = (ch["root"] % 12, tuple(sorted({p % 12 for p in ch["pitch_classes"]})))
        end = ch["start"] + ch["duration"]
        if merged and merged[-1][0] == key:
            merged[-1][2] = max(merged[-1][2], end)
        else:
            merged.append([key, ch["start"], end])
    bar = doc["ticks_per_bar"]
    first, last = merged[0][1], max(m[2] for m in merged)
    out[ids[2]] = (len(merged) - 1) / ((last - first) / bar)
    if len(merged) < 2:
        out[ids[3]] = out[ids[4]] = out[ids[5]] = None
        return out
    shares, motions = [], Counter()
    for (ka, _, _), (kb, _, _) in zip(merged, merged[1:]):
        a, b = set(ka[1]), set(kb[1])
        if a and b:
            shares.append(len(a & b) / min(len(a), len(b)))
        motions[(kb[0] - ka[0]) % 12] += 1
    out[ids[3]] = sum(shares) / len(shares) if shares else None
    out[ids[4]] = entropy(motions)
    tonic = doc["key"]["tonic"]
    ends = cad = 0
    t = first + 4 * bar
    while t <= last:
        before = [i for i, m in enumerate(merged) if m[1] < t]
        if before and before[-1] > 0:
            i = before[-1]
            ends += 1
            d1, d2 = (merged[i - 1][0][0] - tonic) % 12, (merged[i][0][0] - tonic) % 12
            if (d1, d2) in ((7, 0), (5, 0), (7, 9), (7, 8)) or d2 == 7:
                cad += 1
        t += 4 * bar
    out[ids[5]] = cad / ends if ends else None
    return out


def pc_dist(x, y):
    k = abs(x - y) % 12
    return min(k, 12 - k)


def brute_assignment(a, b):
    """Exhaustive search: the smaller pc set takes distinct images in the larger (every ordered choice);
    unmatched pcs of the larger set add their distance to the nearest pc of the smaller set."""
    a, b = sorted({x % 12 for x in a}), sorted({x % 12 for x in b})
    if not a or not b:
        return None
    if len(a) > len(b):
        a, b = b, a
    best = None
    for image in itertools.permutations(b, len(a)):
        cost = sum(pc_dist(x, y) for x, y in zip(a, image))
        cost += sum(min(pc_dist(x, y) for x in a) for y in b if y not in image)
        best = cost if best is None else min(best, cost)
    return float(best)


def voice_family(doc):
    """MG-261 voice family recomputed from dumped notes (exhaustive assignment search)."""
    ids = ["voice.assignment_cost", "voice.outer_contrary_motion", "voice.crossing_rate", "voice.spacing_wide_rate",
           "voice.unresolved_tendency", "voice.parallel_perfect_rate"]
    out = {k: None for k in ids}
    tracks = [t for t in doc["tracks"] if t["role"] not in DRUM_ROLES]
    notes = [n for t in tracks for n in t["notes"] if n["duration"] > 0]
    onsets = sorted({n["start"] for n in notes})

    def sounding_all(pool):
        """Sorted distinct pitches sounding at each onset (sweep with an active list)."""
        order = sorted(pool, key=lambda n: n["start"])
        res, active, k = [], [], 0
        for t in onsets:
            while k < len(order) and order[k]["start"] <= t:
                active.append(order[k])
                k += 1
            active = [n for n in active if n["start"] + n["duration"] > t]
            res.append(sorted({n["pitch"] for n in active}))
        return res

    sons = sounding_all(notes)
    trans = [(x, y) for x, y in zip(sons, sons[1:]) if x != y]
    costs = [brute_assignment(x, y) for x, y in trans if len({p % 12 for p in x}) >= 2 and len({p % 12 for p in y}) >= 2]
    if costs:
        out[ids[0]] = sum(costs) / len(costs)
    moving = contrary = 0
    for x, y in trans:
        if len(x) >= 2 and len(y) >= 2:
            db, ds = y[0] - x[0], y[-1] - x[-1]
            if db and ds:
                moving += 1
                contrary += (db > 0) != (ds > 0)
    if moving:
        out[ids[1]] = contrary / moving
    # crossing: parts = pitched tracks with notes, ordered by lower median pitch
    parts = []
    for t in tracks:
        ps = sorted(n["pitch"] for n in t["notes"] if n["duration"] > 0)
        if ps:
            pool = [n for n in t["notes"] if n["duration"] > 0]
            parts.append((ps[(len(ps) - 1) // 2], pool, sounding_all(pool)))
    obs = cross = 0
    for i in range(len(parts)):
        for j in range(len(parts)):
            if parts[i][0] >= parts[j][0]:
                continue
            for sl, sh in zip(parts[i][2], parts[j][2]):
                if sl and sh:
                    obs += 1
                    cross += sl[-1] > sh[0]
    if obs:
        out[ids[2]] = cross / obs
    big = [s for s in sons if len(s) >= 3]
    if big:
        out[ids[3]] = sum(1 for s in big if any(b - a > 12 for a, b in zip(s[1:], s[2:]))) / len(big)
    tonic = doc["key"]["tonic"]
    chords = doc["chords"]

    def chord_at(t):
        found = None
        for ch in chords:
            if ch["start"] <= t < ch["start"] + ch["duration"]:
                found = ch
        return found

    tend = unres = 0
    for t in tracks:
        line = skyline([n for n in t["notes"]])
        for x, y in zip(line, line[1:]):
            step = y["pitch"] - x["pitch"]
            if x["pitch"] % 12 == (tonic + 11) % 12:
                tend += 1
                unres += step != 1
                continue
            ch = chord_at(x["start"])
            if ch is None:
                continue
            r = ch["root"] % 12
            pcs = {p % 12 for p in ch["pitch_classes"]}
            if {(r + 4) % 12, (r + 7) % 12, (r + 10) % 12} <= pcs and x["pitch"] % 12 == (r + 10) % 12:
                tend += 1
                unres += step not in (-1, -2)
    if tend:
        out[ids[4]] = unres / tend
    pairs = par = 0
    for x, y in trans:
        if len(x) != len(y) or len(x) < 2:
            continue
        for i in range(len(x)):
            for j in range(i + 1, len(x)):
                mi, mj = y[i] - x[i], y[j] - x[j]
                if not mi or not mj:
                    continue
                pairs += 1
                ia, ib = (x[j] - x[i]) % 12, (y[j] - y[i]) % 12
                if (mi > 0) == (mj > 0) and ia == ib and ia in (0, 7):
                    par += 1
    if pairs:
        out[ids[5]] = par / pairs
    return out


MINOR_TYPE = {"minor", "aeolian", "harmonic_minor", "melodic_minor", "dorian", "phrygian", "locrian"}


def tension_family(doc):
    """MG-262 tension family: bar windows rebuilt from the dumped meter map, circle-of-fifths geometry."""
    ids = ["tension.pc_dispersion", "tension.centroid_motion", "tension.key_distance", "tension.curve_correlation",
           "tension.resolution_lag"]
    out = {k: None for k in ids}
    ppq = doc["ppq"]
    meters = sorted(doc["meters"], key=lambda m: m["bar"]) or [{"bar": 0, "numerator": 4, "denominator": 4}]
    notes = [n for t in doc["tracks"] if t["role"] not in DRUM_ROLES for n in t["notes"] if n["duration"] > 0]
    if not notes:
        return out
    last_end = max(n["start"] + n["duration"] for n in notes)

    def meter(b):
        cur = meters[0]
        for m in meters:
            if m["bar"] <= b:
                cur = m
        return cur

    def key_at(b):
        k = (doc["key"]["tonic"], doc["key"]["scale"])
        for kc in sorted(doc["key_changes"], key=lambda x: x["bar"]):
            if kc["bar"] <= b:
                k = (kc["tonic"], kc["scale"])
        return k

    def point(pc):
        a = 2 * math.pi * ((7 * pc) % 12) / 12
        return math.cos(a), math.sin(a)

    windows = []  # (bar, cx, cy, disp, kd, tension)
    b, start = 0, 0
    while start < last_end:
        m = meter(b)
        end = start + (ppq * 4 // m["denominator"]) * m["numerator"]
        w = Counter()
        for n in notes:
            ov = min(end, n["start"] + n["duration"]) - max(start, n["start"])
            if ov > 0:
                w[n["pitch"] % 12] += ov
        tot = sum(w.values())
        if tot > 0:
            cx = sum(v * point(pc)[0] for pc, v in w.items()) / tot
            cy = sum(v * point(pc)[1] for pc, v in w.items()) / tot
            tonic, scale = key_at(b)
            third = 3 if scale in MINOR_TYPE else 4
            tri = [point(tonic % 12), point((tonic + third) % 12), point((tonic + 7) % 12)]
            kx, ky = sum(p[0] for p in tri) / 3, sum(p[1] for p in tri) / 3
            disp = 1 - math.hypot(cx, cy)
            kd = math.hypot(cx - kx, cy - ky)
            windows.append((b, cx, cy, disp, kd, (kd / 2 + disp) / 2))
        b, start = b + 1, end
    out[ids[0]] = sum(w[3] for w in windows) / len(windows)
    out[ids[2]] = sum(w[4] for w in windows) / len(windows)
    if len(windows) >= 2:
        out[ids[1]] = sum(math.hypot(x[1] - y[1], x[2] - y[2]) for x, y in zip(windows, windows[1:])) / (len(windows) - 1)
    planned, measured, lags = [], [], []
    for sec in doc["sections"]:
        lo, hi = sec["start_bar"], sec["start_bar"] + sec["bars"]
        ws = [w for w in windows if lo <= w[0] < hi]
        if not ws:
            continue
        planned.append(sec["tension"])
        measured.append(sum(w[5] for w in ws) / len(ws))
        if len(ws) < 2:
            continue
        ts = [w[5] for w in ws]
        peak = max(ts)
        p = ts.index(peak)
        mn = min(ts)
        if peak - mn <= 1e-12:
            continue
        thr = peak - 0.5 * (peak - mn)
        lag = None
        for i in range(p + 1, len(ws)):
            if ts[i] <= thr + 1e-12:
                lag = ws[i][0] - ws[p][0]
                break
        lags.append(lag if lag is not None else hi - ws[p][0])
    if len(planned) >= 3:
        mp, mm = sum(planned) / len(planned), sum(measured) / len(measured)
        sxy = sum((a - mp) * (b2 - mm) for a, b2 in zip(planned, measured))
        sxx = sum((a - mp) ** 2 for a in planned)
        syy = sum((b2 - mm) ** 2 for b2 in measured)
        if sxx > 1e-12 and syy > 1e-12:
            out[ids[3]] = sxy / math.sqrt(sxx * syy)
    if lags:
        out[ids[4]] = sum(lags) / len(lags)
    return out


def level_table(num, den):
    """Metrical level per sixteenth slot of a num/den bar (0 = bar start), or None if unsupported."""
    if num < 1 or den not in (1, 2, 4, 8, 16):
        return None
    n = num * 16 // den
    if den == 8 and num in (6, 9, 12):
        splits = ([num // 3] if num // 3 > 1 else []) + [3, 2]
    else:
        splits = {1: [], 2: [2], 3: [3], 4: [2, 2]}.get(num, [num])
        per_beat = 16 // den
        while per_beat > 1:
            splits.append(2)
            per_beat //= 2
    units = [n]
    for sp in splits:
        units.append(units[-1] // sp)
    return [next(k for k, u in enumerate(units) if slot % u == 0) for slot in range(n)]


def rhythm_family(doc):
    """MG-263 rhythm.ext: own deswing, sixteenth quantization, hierarchy and LHL loop."""
    ids = ["rhythm.onset_entropy", "rhythm.ioi_median", "rhythm.duration_entropy", "rhythm.lhl_syncopation",
           "rhythm.pattern_similarity", "rhythm.metric_accent_alignment"]
    out = {k: None for k in ids}
    ppq = doc["ppq"]
    unit = ppq / 4
    swing = 0.5
    try:
        v = float(doc["metadata"].get("analysis.swing", "0.5"))
        if 0 < v < 1:
            swing = v
    except ValueError:
        pass
    meters = sorted(doc["meters"], key=lambda m: m["bar"]) or [{"bar": 0, "numerator": 4, "denominator": 4}]
    tracks = [[n for n in t["notes"] if n["duration"] > 0] for t in doc["tracks"]]
    allnotes = [n for t in tracks for n in t]
    if not allnotes:
        return out
    last = max(n["start"] + n["duration"] for n in allnotes)
    bars = []  # (start_tick, num, den)
    b, start = 0, 0
    while start <= last + 4 * ppq * 4:
        m = [x for x in meters if x["bar"] <= b][-1]
        bars.append((start, m["numerator"], m["denominator"]))
        start += (ppq * 4 // m["denominator"]) * m["numerator"]
        b += 1

    def bar_of(tick):
        i = 0
        while i + 1 < len(bars) and bars[i + 1][0] <= tick:
            i += 1
        return i

    def grid(tick):
        bi = bar_of(tick)
        bs = bars[bi][0]
        tib = tick - bs
        if swing == 0.5:
            t2 = float(tick)
        else:
            q = (tib // ppq) * ppq
            x = tib - q
            sp = swing * ppq
            half = ppq / 2.0
            xd = x * half / sp if x < sp else half + (x - sp) * half / (ppq - sp)
            t2 = bs + q + xd
        return math.floor(t2 / unit + 0.5)

    def info(g):
        bi = bar_of(int(g * unit))
        bs, num, den = bars[bi]
        slot = int((g * unit - bs) // unit)
        return bi, slot, num, den

    lv_cache = {}

    def level(g):
        bi, slot, num, den = info(g)
        key = (num, den)
        if key not in lv_cache:
            lv_cache[key] = level_table(num, den)
        return lv_cache[key][slot]

    onset_vel = Counter()
    for n in allnotes:
        onset_vel[grid(n["start"])] += n["velocity"]
    gs = sorted(onset_vel)
    hist = Counter()
    maxslots = 0
    for g in gs:
        bi, slot, num, den = info(g)
        hist[(num, den, slot)] += 1
        maxslots = max(maxslots, num * 16 // den)
    out[ids[0]] = entropy(hist)
    if len(gs) >= 2:
        iv = sorted(b2 - a for a, b2 in zip(gs, gs[1:]))
        k = len(iv)
        med = iv[k // 2] if k % 2 else (iv[k // 2 - 1] + iv[k // 2]) / 2
        out[ids[1]] = med / 4
    out[ids[2]] = entropy(Counter(min(64, max(1, math.floor(n["duration"] / unit + 0.5))) for n in allnotes))
    total = pairs = 0
    for t in tracks:
        tg = sorted({grid(n["start"]) for n in t})
        for a, b2 in zip(tg, tg[1:]):
            pairs += 1
            # a gap longer than 128 sixteenths always contains a bar start (strength 0)
            between = [-level(x) for x in range(a + 1, b2)] if b2 - a <= 128 else [0]
            if between and max(between) > -level(a):
                total += max(between) - (-level(a))
    if pairs:
        out[ids[3]] = total / pairs
    per_bar = defaultdict(set)
    for g in gs:
        bi, slot, num, den = info(g)
        per_bar[bi].add(slot)
    keep = sorted(per_bar)[:256]
    sims = []
    for i in range(len(keep)):
        for j in range(i + 1, len(keep)):
            ni = bars[keep[i]][1] * 16 // bars[keep[i]][2]
            nj = bars[keep[j]][1] * 16 // bars[keep[j]][2]
            if ni != nj:
                continue
            sims.append(1 - len(per_bar[keep[i]] ^ per_bar[keep[j]]) / ni)
    if sims:
        out[ids[4]] = sum(sims) / len(sims)
    if len(gs) >= 3:
        acc = [onset_vel[g] for g in gs]
        st = [-level(g) for g in gs]
        ma, ms = sum(acc) / len(acc), sum(st) / len(st)
        sxy = sum((a - ma) * (b2 - ms) for a, b2 in zip(acc, st))
        sxx = sum((a - ma) ** 2 for a in acc)
        syy = sum((b2 - ms) ** 2 for b2 in st)
        if sxx > 1e-12 and syy > 1e-12:
            out[ids[5]] = sxy / math.sqrt(sxx * syy)
    return out


def grid_context(doc):
    """Sixteenth grid rebuilt from the dumped meter map and swing (same documented rules as MG-263)."""
    ppq = doc["ppq"]
    unit = ppq / 4
    swing = 0.5
    try:
        v = float(doc["metadata"].get("analysis.swing", "0.5"))
        if 0 < v < 1:
            swing = v
    except ValueError:
        pass
    meters = sorted(doc["meters"], key=lambda m: m["bar"]) or [{"bar": 0, "numerator": 4, "denominator": 4}]
    notes = [n for t in doc["tracks"] for n in t["notes"] if n["duration"] > 0]
    last = max((n["start"] + n["duration"] for n in notes), default=0)
    bars = []
    b, start = 0, 0
    while start <= last + 16 * ppq:
        m = [x for x in meters if x["bar"] <= b][-1]
        bars.append((start, m["numerator"], m["denominator"]))
        start += (ppq * 4 // m["denominator"]) * m["numerator"]
        b += 1

    def bar_of(tick):
        lo, hi = 0, len(bars) - 1
        while lo < hi:
            mid = (lo + hi + 1) // 2
            if bars[mid][0] <= tick:
                lo = mid
            else:
                hi = mid - 1
        return lo

    def grid(tick):
        bs = bars[bar_of(tick)][0]
        tib = tick - bs
        if swing == 0.5:
            t2 = float(tick)
        else:
            q = (tib // ppq) * ppq
            x = tib - q
            sp = swing * ppq
            half = ppq / 2.0
            xd = x * half / sp if x < sp else half + (x - sp) * half / (ppq - sp)
            t2 = bs + q + xd
        return math.floor(t2 / unit + 0.5)

    def info(g):
        bi = bar_of(int(g * unit))
        bs, num, den = bars[bi]
        return bi, int((g * unit - bs) // unit), num, den

    return grid, info, bars


def tick_ms(doc, tick):
    """Milliseconds at a tick from the dumped tempo map (piecewise constant)."""
    ppq = doc["ppq"]
    tempos = sorted(doc["tempos"], key=lambda t: t["tick"]) or [{"tick": 0, "micros": 500000}]
    secs, prev, micros = 0.0, 0, tempos[0]["micros"]
    for t in tempos:
        if t["tick"] >= tick:
            break
        secs += (t["tick"] - prev) * micros / (1e6 * ppq)
        prev, micros = t["tick"], t["micros"]
    secs += (tick - prev) * micros / (1e6 * ppq)
    return secs * 1000.0


def pearson(xs, ys):
    mx, my = sum(xs) / len(xs), sum(ys) / len(ys)
    sxy = sum((a - mx) * (b - my) for a, b in zip(xs, ys))
    sxx = sum((a - mx) ** 2 for a in xs)
    syy = sum((b - my) ** 2 for b in ys)
    if sxx <= 1e-12 or syy <= 1e-12:
        return None
    return sxy / math.sqrt(sxx * syy)


def groove_family(doc):
    """MG-264 groove family: own part/kick detection, tolerance matching, grid and tick-to-ms."""
    ids = ["groove.kick_bass_alignment", "groove.complementary_coverage", "groove.accent_agreement",
           "groove.onset_collision_density", "groove.timing_deviation"]
    out = {k: None for k in ids}
    tol = doc["ppq"] // 8
    parts = [t for t in doc["tracks"] if any(n["duration"] > 0 for n in t["notes"])]
    if not parts:
        return out

    def is_drum(t):
        return t["role"] in DRUM_ROLES or t.get("channel") == 9

    kicks = sorted({n["start"] for t in parts if is_drum(t) for n in t["notes"] if n["duration"] > 0 and n["pitch"] in (35, 36)})
    bass = sorted({n["start"] for t in parts if t["role"] == "bass" for n in t["notes"] if n["duration"] > 0})
    if kicks and bass:
        mk = sum(1 for k in kicks if any(abs(k - b) <= tol for b in bass))
        mb = sum(1 for b in bass if any(abs(k - b) <= tol for k in kicks))
        out[ids[0]] = (mk + mb) / (len(kicks) + len(bass))
    if len(parts) < 2:
        return out
    grid, info, bars = grid_context(doc)
    slots = [{grid(n["start"]) for n in t["notes"] if n["duration"] > 0} for t in parts]
    union = set().union(*slots)
    busiest = max(len(s) for s in slots)
    last_bar = max(info(g)[0] for g in union)
    universe = sum(num * 16 // den for _, num, den in bars[:last_bar + 1])
    if universe - busiest > 0:
        out[ids[1]] = (len(union) - busiest) / (universe - busiest)
    out[ids[3]] = sum(1 for g in union if sum(1 for s in slots if g in s) >= 2) / len(union)
    profiles = []
    for t in parts:
        loud = {}
        for n in t["notes"]:
            if n["duration"] > 0:
                g = grid(n["start"])
                loud[g] = max(loud.get(g, 0), n["velocity"])
        acc = defaultdict(list)
        for g, v in loud.items():
            _, slot, num, den = info(g)
            acc[(num, den, slot)].append(v)
        profiles.append({k: sum(v) / len(v) for k, v in acc.items()})
    rs = []
    for i in range(len(profiles)):
        for j in range(i + 1, len(profiles)):
            keys = sorted(set(profiles[i]) & set(profiles[j]))
            if len(keys) >= 3:
                r = pearson([profiles[i][k] for k in keys], [profiles[j][k] for k in keys])
                if r is not None:
                    rs.append(r)
    if rs:
        out[ids[2]] = sum(rs) / len(rs)
    ons = [sorted({n["start"] for n in t["notes"] if n["duration"] > 0}) for t in parts]
    devs = []
    for i in range(len(ons)):
        for j in range(i + 1, len(ons)):
            for a in ons[i]:
                best = None
                k = bisect.bisect_left(ons[j], a)
                for b in ons[j][max(0, k - 1):k + 1]:  # ascending: the earlier candidate wins ties
                    if abs(b - a) <= tol and (best is None or abs(b - a) < abs(best - a)):
                        best = b
                if best is not None:
                    devs.append(abs(tick_ms(doc, a) - tick_ms(doc, best)))
    if devs:
        out[ids[4]] = sum(devs) / len(devs)
    return out


def meter_bars(doc, until):
    """(start, ticks_per_beat, beats) for consecutive bars from the dumped meter map while start < until."""
    ppq = doc["ppq"]
    meters = sorted(doc["meters"], key=lambda m: m["bar"]) or [{"bar": 0, "numerator": 4, "denominator": 4}]
    out, b, start = [], 0, 0
    while start < until:
        m = [x for x in meters if x["bar"] <= b][-1]
        tpb = ppq * 4 // m["denominator"]
        out.append((start, tpb, m["numerator"]))
        start += tpb * m["numerator"]
        b += 1
    return out


def texture_family(doc):
    """MG-265 texture family: brute-force segment scan, own beat walk and bar assignment."""
    ids = ["texture.polyphony_mean", "texture.polyphony_variance", "texture.empty_beat_rate", "texture.sustained_overlap",
           "texture.register_occupancy", "texture.active_track_variance", "texture.density_arc"]
    out = {k: None for k in ids}
    pitched = [n for t in doc["tracks"] if t["role"] not in DRUM_ROLES for n in t["notes"]
               if n["duration"] > 0 and 0 <= n["pitch"] <= 127]
    if pitched:
        cuts = sorted({n["start"] for n in pitched} | {n["start"] + n["duration"] for n in pitched})
        segs = []
        for a, b in zip(cuts, cuts[1:]):
            ps = {n["pitch"] for n in pitched if n["start"] <= a < n["start"] + n["duration"]}
            if ps:
                segs.append((b - a, len(ps), len({p // 12 for p in ps})))
        tot = sum(s[0] for s in segs)
        mean = sum(s[0] * s[1] for s in segs) / tot
        out[ids[0]] = mean
        out[ids[1]] = sum(s[0] * (s[1] - mean) ** 2 for s in segs) / tot
        out[ids[4]] = sum(s[0] * s[2] for s in segs) / tot
        onsets = sorted({n["start"] for n in pitched})
        if len(onsets) >= 2:
            held = sum(1 for t in onsets if any(n["start"] < t < n["start"] + n["duration"] for n in pitched))
            out[ids[3]] = held / len(onsets)
    tracks = [[n for n in t["notes"] if n["duration"] > 0] for t in doc["tracks"]]
    alln = [n for t in tracks for n in t]
    if not alln:
        return out
    end = max(n["start"] + n["duration"] for n in alln)
    beats = []
    for start, tpb, nb in meter_bars(doc, end):
        for k in range(nb):
            if start + k * tpb < end:
                beats.append((start + k * tpb, start + (k + 1) * tpb))
    beats = beats[:65536]
    act = [sum(1 for t in tracks if any(n["start"] < e and n["start"] + n["duration"] > s for n in t)) for s, e in beats]
    out[ids[2]] = sum(1 for a in act if a == 0) / len(beats)
    if len(beats) >= 2:
        m = sum(act) / len(act)
        out[ids[5]] = sum((a - m) ** 2 for a in act) / len(act)
    last = max(n["start"] for n in alln)
    dens = []
    for start, tpb, nb in meter_bars(doc, last + 1):
        dens.append(sum(1 for n in alln if start <= n["start"] < start + tpb * nb) / (tpb * nb / doc["ppq"]))
    if len(dens) >= 3:
        B = len(dens)
        r = pearson(dens, [math.sin(math.pi * (i + 0.5) / B) for i in range(B)])
        if r is not None:
            out[ids[6]] = r
    return out


def form_family(doc):
    """MG-266 form family: own bar assignment from the meter map, Jaccard matrix, block scan, novelty, phrases."""
    ids = ["form.self_similarity_mean", "form.repeated_block_coverage", "form.section_contrast", "form.motif_recurrence",
           "form.boundary_novelty", "form.phrase_length_entropy"]
    out = {k: None for k in ids}
    ppq = doc["ppq"]
    pitched = [n for t in doc["tracks"] if t["role"] not in DRUM_ROLES for n in t["notes"] if n["duration"] > 0 and n["start"] >= 0]
    # phrases on the baseline melody line
    line = melody_line(doc)
    phrases = []
    start = end = None
    for n in line:
        if n["duration"] <= 0:
            continue
        if start is not None:
            bstart, tpb, _ = [b for b in meter_bars(doc, n["start"] + 1) if b[0] <= n["start"]][-1]
            if n["start"] - end >= tpb:
                phrases.append((end - start) / ppq)
                start = None
        if start is None:
            start, end = n["start"], n["start"] + n["duration"]
        else:
            end = max(end, n["start"] + n["duration"])
    if start is not None:
        phrases.append((end - start) / ppq)
    if len(phrases) >= 2:
        out[ids[5]] = entropy(Counter(math.floor(x + 0.5) for x in phrases))
    if not pitched:
        return out
    last = max(n["start"] for n in pitched)
    bars = meter_bars(doc, last + 1)
    B = min(len(bars), 256)
    mat = [set() for _ in range(B)]
    for bi in range(B):
        s0, tpb, nb = bars[bi]
        ons = [n for n in pitched if s0 <= n["start"] < s0 + tpb * nb]
        if ons:
            low = min(n["pitch"] for n in ons)
            mat[bi] = {(math.floor((n["start"] - s0) / (ppq / 4) + 0.5), n["pitch"] - low) for n in ons}

    def S(i, j):
        a, b = mat[i], mat[j]
        return len(a & b) / len(a | b) if a and b else 0.0

    E = [b for b in range(B) if mat[b]]
    if len(E) >= 2:
        pairs = [S(a, b) for x, a in enumerate(E) for b in E[x + 1:]]
        out[ids[0]] = sum(pairs) / len(pairs)
        cov = set()
        for k in range(1, B):
            for i in range(0, B - k):
                # start of a maximal run only
                if not (mat[i] and S(i, i + k) == 1.0) or (i > 0 and mat[i - 1] and S(i - 1, i - 1 + k) == 1.0):
                    continue
                r = 0
                while i + r + k < B and mat[i + r] and S(i + r, i + r + k) == 1.0:
                    r += 1
                if min(r, k) >= 2:
                    cov |= set(range(i, i + r)) | set(range(i + k, i + k + r))
        out[ids[1]] = sum(1 for b in E if b in cov) / len(E)
        out[ids[3]] = sum(1 for a in E if any(S(a, b) >= 0.75 for b in E if b != a)) / len(E)
    secs = []
    for s in sorted(doc["sections"], key=lambda s: s["start_bar"]):
        bs = [b for b in range(max(0, s["start_bar"]), min(B, s["start_bar"] + s["bars"])) if mat[b]]
        if bs:
            secs.append(bs)
    if len(secs) >= 2:
        cs = [1 - sum(S(a, b) for a in x for b in y) / (len(x) * len(y)) for x, y in zip(secs, secs[1:])]
        out[ids[2]] = sum(cs) / len(cs)
    starts = sorted({s["start_bar"] for s in doc["sections"] if 2 <= s["start_bar"] <= B - 2})
    if starts:
        nov = [(S(i - 2, i - 1) + S(i, i + 1)) / 2 - (S(i - 2, i) + S(i - 2, i + 1) + S(i - 1, i) + S(i - 1, i + 1)) / 4 for i in starts]
        out[ids[4]] = sum(nov) / len(nov)
    return out


def levenshtein(a, b):
    d = list(range(len(b) + 1))
    for i in range(1, len(a) + 1):
        prev, d[0] = d[0], i
        for j in range(1, len(b) + 1):
            cur = min(d[j] + 1, d[j - 1] + 1, prev + (a[i - 1] != b[j - 1]))
            prev, d[j] = d[j], cur
    return d[len(b)]


def development_family(doc):
    """MG-267 development family: cells of four melody intervals against the opening motif."""
    ids = ["development.motif_edit_distance", "development.transformation_diversity", "development.thematic_return_timing",
           "development.novelty_ratio", "development.repetition_balance"]
    out = {k: None for k in ids}
    line = melody_line(doc)
    iv = [b["pitch"] - a["pitch"] for a, b in zip(line, line[1:])]
    ioi = [b["start"] - a["start"] for a, b in zip(line, line[1:])]
    n = len(iv)
    if n >= 4:
        m = iv[:4]
        occ = [line[p]["start"] for p in range(n - 3) if iv[p:p + 4] == m]
        if len(occ) >= 2:
            gaps = [(b - a) / doc["ppq"] for a, b in zip(occ, occ[1:])]
            out[ids[2]] = sum(gaps) / len(gaps)
    if n >= 5:
        windows = [tuple(iv[p:p + 4]) for p in range(n - 3)]
        out[ids[3]] = sum(1 for p in range(1, n - 3) if windows[p] not in windows[:p]) / (n - 4)
    cells = n // 4
    if cells >= 2:
        m, mr = iv[:4], ioi[:4]
        classes, eds = [], []
        for j in range(1, cells):
            c, r = iv[4 * j:4 * j + 4], ioi[4 * j:4 * j + 4]
            eds.append(levenshtein(c, m))
            if c == m:
                if all(x > 0 for x in mr) and len({r[k] / mr[k] for k in range(4)}) == 1:
                    q = r[0] / mr[0]
                    classes.append("repeat" if q == 1 else "augmentation" if q > 1 else "diminution")
                else:
                    classes.append("variation")
            elif c == [-x for x in m]:
                classes.append("inversion")
            elif c == [-x for x in reversed(m)]:
                classes.append("retrograde")
            elif c == list(reversed(m)):
                classes.append("retrograde_inversion")
            elif levenshtein(c, m) <= 1:
                classes.append("variation")
            else:
                classes.append("other")
        out[ids[0]] = sum(eds) / len(eds)
        out[ids[1]] = float(len({k for k in classes if k != "other"}))
        rel = sum(1 for k in classes if k != "other") / len(classes)
        out[ids[4]] = 4 * rel * (1 - rel)
    return out


def expressive_family(doc):
    """MG-268 expressive family: own bar assignment, gate ratios, tempo integration, phrases and eta squared."""
    ids = ["expressive.velocity_contour_correlation", "expressive.dynamic_range", "expressive.articulation_ratio",
           "expressive.tempo_deviation", "expressive.phrase_end_lengthening", "expressive.accent_consistency"]
    out = {k: None for k in ids}
    ppq = doc["ppq"]
    line = [n for n in melody_line(doc) if n["duration"] > 0]
    if len(line) >= 3:
        vel = [n["velocity"] for n in line]
        pit = [n["pitch"] for n in line]
        if len(set(vel)) > 1 and len(set(pit)) > 1:
            out[ids[0]] = pearson(pit, vel)
    pitched_tracks = [[n for n in t["notes"] if n["duration"] > 0] for t in doc["tracks"] if t["role"] not in DRUM_ROLES]
    pnotes = [n for t in pitched_tracks for n in t]
    if pnotes:
        last = max(max(n["start"] for n in pnotes), 0)
        bars = meter_bars(doc, last + 1)
        by_bar = defaultdict(list)
        for n in pnotes:
            bi = max(i for i, (s0, tpb, nb) in enumerate(bars) if s0 <= max(n["start"], 0))
            by_bar[bi].append(n["velocity"])
        if len(by_bar) >= 2 and len({n["velocity"] for n in pnotes}) > 1:
            means = [sum(v) / len(v) for v in by_bar.values()]
            out[ids[1]] = max(means) - min(means)
    ratios = []
    for t in pitched_tracks:
        onsets = sorted({n["start"] for n in t})
        for n in t:
            later = [o for o in onsets if o > n["start"]]
            if later:
                ratios.append(min(1.0, n["duration"] / (later[0] - n["start"])))
    if ratios:
        out[ids[2]] = sum(ratios) / len(ratios)
    alln = [n for t in doc["tracks"] for n in t["notes"] if n["duration"] > 0]
    if alln:
        end = max(n["start"] + n["duration"] for n in alln)
        if end > 0:
            tempos = sorted(doc["tempos"], key=lambda t: t["tick"]) or [{"tick": 0, "micros": 500000}]

            def bpm_at(tick):
                cur = [t for t in tempos if t["tick"] <= tick]
                return 60e6 / (cur[-1] if cur else tempos[0])["micros"]
            cuts = sorted({0, end} | {t["tick"] for t in tempos if 0 < t["tick"] < end})
            seg = [(b - a, bpm_at(a)) for a, b in zip(cuts, cuts[1:])]
            mean = sum(l * b for l, b in seg) / end
            out[ids[3]] = sum(l * abs(b - mean) for l, b in seg) / end / mean
    # phrases (MG-266 rule) on the melody line
    phrases, cur, end_so_far = [], [], 0
    for n in line:
        if cur:
            _, tpb, _ = [b for b in meter_bars(doc, n["start"] + 1) if b[0] <= n["start"]][-1]
            if n["start"] - end_so_far >= tpb:
                phrases.append(cur)
                cur = []
        if not cur:
            end_so_far = n["start"] + n["duration"]
        else:
            end_so_far = max(end_so_far, n["start"] + n["duration"])
        cur.append(n)
    if cur:
        phrases.append(cur)
    lens = [p[-1]["duration"] / (sum(x["duration"] for x in p[:-1]) / (len(p) - 1)) for p in phrases if len(p) >= 3]
    if lens:
        out[ids[4]] = sum(lens) / len(lens)
    grid, info, _ = grid_context(doc)
    pos = defaultdict(list)
    for n in alln:
        _, slot, num, den = info(grid(n["start"]))
        pos[(num, den, slot)].append(n["velocity"])
    groups = [v for v in pos.values() if len(v) >= 2]
    vals = [x for v in groups for x in v]
    if vals and len(set(vals)) > 1:
        m = sum(vals) / len(vals)
        total = sum((x - m) ** 2 for x in vals)
        within = sum(sum((x - sum(v) / len(v)) ** 2 for x in v) for v in groups)
        out[ids[5]] = 1 - within / total
    return out


AUDIO_IDS = ["audio.rms_dbfs", "audio.peak_dbfs", "audio.clipping_ratio", "audio.crest_factor_db",
             "audio.silence_fraction", "audio.transient_density", "audio.spectral_centroid_hz"]


def fft(xs):
    """Iterative radix-2 Cooley-Tukey FFT of a complex list whose length is a power of two."""
    n = len(xs)
    a = list(xs)
    j = 0
    for i in range(1, n):
        bit = n >> 1
        while j & bit:
            j ^= bit
            bit >>= 1
        j |= bit
        if i < j:
            a[i], a[j] = a[j], a[i]
    size = 2
    while size <= n:
        half = size // 2
        tw = [complex(math.cos(-2 * math.pi * k / size), math.sin(-2 * math.pi * k / size)) for k in range(half)]
        for start in range(0, n, size):
            for k in range(half):
                u = a[start + k]
                v = a[start + k + half] * tw[k]
                a[start + k] = u + v
                a[start + k + half] = u - v
        size *= 2
    return a


def audio_family(rate, channels, samples):
    """MG-269: the seven descriptors recomputed from interleaved int16 samples (own windowing, own FFT)."""
    out = {k: None for k in AUDIO_IDS}
    if channels not in (1, 2) or not 8000 <= rate <= 192000 or not samples or len(samples) % channels:
        return out
    n = len(samples) // channels
    if channels == 1:
        mono = [s / 32768 for s in samples]
    else:
        mono = [(samples[2 * i] / 32768 + samples[2 * i + 1] / 32768) / 2 for i in range(n)]
    seconds = n / rate
    peak = max(abs(s) for s in samples) / 32768
    out["audio.peak_dbfs"] = 20 * math.log10(peak) if peak > 0 else -120.0
    out["audio.clipping_ratio"] = sum(1 for s in samples if abs(s) >= 32767) / len(samples)
    w = rate // 100
    env = []
    for s0 in range(0, n, w):
        seg = mono[s0:s0 + w]
        env.append(math.sqrt(sum(x * x for x in seg) / len(seg)))
    silent_thr, onset_thr = 10 ** (-60 / 20), 10 ** (-40 / 20)
    silent = sum(1 for e in env if e < silent_thr)
    out["audio.silence_fraction"] = silent / len(env)
    if silent == len(env):
        return out
    rms = math.sqrt(sum(x * x for x in mono) / n)
    out["audio.rms_dbfs"] = 20 * math.log10(rms)
    out["audio.crest_factor_db"] = 20 * math.log10(max(abs(x) for x in mono) / rms)
    count, last, prev = 0, None, 0.0
    for k, e in enumerate(env):
        if e >= onset_thr and e >= 2 * prev and (last is None or k - last >= 5):
            count += 1
            last = k
        prev = e
    out["audio.transient_density"] = count / seconds
    big = 1024
    win = [0.5 - 0.5 * math.cos(2 * math.pi * j / big) for j in range(big)]
    cents = []
    for b in range(n // big):
        blk = mono[b * big:(b + 1) * big]
        if math.sqrt(sum(x * x for x in blk) / big) < silent_thr:
            continue
        spec = fft([complex(x * wj, 0.0) for x, wj in zip(blk, win)])
        mags = [abs(spec[k]) for k in range(big // 2 + 1)]
        tot = sum(mags)
        if tot > 0:
            cents.append(sum(k * rate / big * m for k, m in enumerate(mags)) / tot)
    if cents:
        out["audio.spectral_centroid_hz"] = sum(cents) / len(cents)
    return out


def read_wav(path):
    import array
    import wave
    with wave.open(str(path), "rb") as f:
        assert f.getsampwidth() == 2
        data = array.array("h")
        data.frombytes(f.readframes(f.getnframes()))
        if sys.byteorder == "big":
            data.byteswap()
        return f.getframerate(), f.getnchannels(), list(data)


def write_wav(path, rate, channels, samples):
    import array
    import wave
    data = array.array("h", samples)
    if sys.byteorder == "big":
        data.byteswap()
    with wave.open(str(path), "wb") as f:
        f.setnchannels(channels)
        f.setsampwidth(2)
        f.setframerate(rate)
        f.writeframes(data.tobytes())


def analytic_clips():
    """Original synthetic PCM fixtures with closed-form expectations: (name, rate, channels, samples, closed)."""
    def q(x):
        return int(math.floor(max(-1.0, min(1.0, x)) * 32767 + 0.5))

    def gen(seconds, channels, f, rate=22050):
        out = []
        for i in range(int(round(seconds * rate))):
            s = q(f(i / rate))
            out += [s] * channels
        return out
    sine = lambda t: 0.5 * math.sin(2 * math.pi * 1000 * t)
    clicks = [0] * 44100
    for k in range(8):
        clicks[int(math.floor(k * 0.25 * 22050 + 0.5))] = 32767
    db = lambda x: 20 * math.log10(x)
    return [
        ("sine_stereo", 22050, 2, gen(1.0, 2, sine),
         {"audio.rms_dbfs": (db(0.5 / math.sqrt(2)), 0.01), "audio.peak_dbfs": (db(0.5), 0.01), "audio.crest_factor_db": (10 * math.log10(2), 0.01),
          "audio.silence_fraction": (0.0, 0.0), "audio.clipping_ratio": (0.0, 0.0), "audio.spectral_centroid_hz": (1000.0, 20.0)}),
        ("sine_44k_mono", 44100, 1, gen(0.5, 1, sine, 44100), {"audio.spectral_centroid_hz": (1000.0, 20.0), "audio.rms_dbfs": (db(0.5 / math.sqrt(2)), 0.01)}),
        ("half_silence", 22050, 1, gen(1.0, 1, lambda t: sine(t) if t < 0.5 else 0.0), {"audio.silence_fraction": (0.5, 0.0101), "audio.rms_dbfs": (db(0.5 / math.sqrt(2)) - 10 * math.log10(2), 0.01)}),
        ("square_full_scale", 22050, 2, gen(0.5, 2, lambda t: 1.0 if (t * 100) % 1.0 < 0.5 else -1.0), {"audio.clipping_ratio": (1.0, 0.0), "audio.crest_factor_db": (0.0, 1e-9)}),
        ("click_train", 22050, 1, clicks, {"audio.transient_density": (4.0, 0.0)}),
        ("short", 22050, 1, gen(1000 / 22050, 1, sine), {"audio.spectral_centroid_hz": (None, 0.0)}),
        ("digital_silence", 22050, 2, [0] * 44100, {"audio.silence_fraction": (1.0, 0.0), "audio.rms_dbfs": (None, 0.0), "audio.peak_dbfs": (-120.0, 0.0)}),
    ]


def compare_audio(name, expected, actual):
    bad = 0
    for mid, ev in expected.items():
        av = actual.get(mid)
        if av is None:
            print(f"{name}: {mid} missing from C++ output")
            bad += 1
        elif ev is None:
            if not av["unknown"]:
                print(f"{name}: {mid} expected unknown, C++ raw={av['raw']}")
                bad += 1
        elif av["unknown"] or abs(av["raw"] - ev) > 1e-9 * max(1.0, abs(ev)):
            print(f"{name}: {mid} oracle={ev!r} C++={av}")
            bad += 1
    return bad


def audio_checks(tool, fixtures):
    """Analytic WAVs written here, described by C++ and recomputed here; fixture previews rendered by C++ and recomputed here."""
    import tempfile
    from pathlib import Path
    bad = checked = 0
    with tempfile.TemporaryDirectory() as tmp:
        for name, rate, ch, samples, closed in analytic_clips():
            path = Path(tmp) / f"{name}.wav"
            write_wav(path, rate, ch, samples)
            doc = json.loads(subprocess.run([*tool, "audio-describe", str(path)], check=True, capture_output=True, text=True).stdout)
            actual = {m["id"]: m for m in doc["metrics"]}
            expected = audio_family(rate, ch, samples)
            bad += compare_audio("pcm:" + name, expected, actual)
            checked += len(expected)
            for mid, (val, tol) in closed.items():
                got = expected[mid]
                if (val is None) != (got is None) or (val is not None and abs(got - val) > tol):
                    print(f"pcm:{name}: {mid} closed form {val} +/- {tol}, oracle {got}")
                    bad += 1
                checked += 1
        for fx, actual in fixtures:
            path = Path(tmp) / f"{fx}.wav"
            subprocess.run([*tool, "audio-render", fx, str(path)], check=True)
            rate, ch, samples = read_wav(path)
            expected = audio_family(rate, ch, samples)
            bad += compare_audio("preview:" + fx, expected, actual)
            checked += len(expected)
    return bad, checked


DIVERSITY_BATCH = ["empty", "single_note", "drums_only", "c_major_song", "dissonant_cluster", "syncopated_expressive", "reference_trance"]
DIVERSITY_REFS = ["c_major_song", "syncopated_expressive", "dissonant_cluster", "reference_trance"]


def py_fingerprint(tracks, k=4):
    """MG-270: set of k-step (interval, rhythm class) units over every pitched track's skyline."""
    units = set()
    for t in tracks:
        if t["role"] in DRUM_ROLES:
            continue
        line = skyline([n for n in t["notes"] if n["duration"] > 0])
        if len(line) < k + 2:
            continue
        steps = []
        for i in range(2, len(line)):
            ratio = (line[i]["start"] - line[i - 1]["start"]) / (line[i - 1]["start"] - line[i - 2]["start"])
            rhythm = max(-6, min(6, round(2 * math.log2(ratio))))
            steps.append((max(-12, min(12, line[i]["pitch"] - line[i - 1]["pitch"])), rhythm))
        for j in range(len(steps) - k + 1):
            units.add(tuple(steps[j:j + k]))
    return units


def py_jaccard(a, b):
    return len(a & b) / len(a | b)


def diversity_checks(tool, docs):
    """Batch = reference fixtures + c_major_song transposed +3 + c_major_song with every tick doubled (built here from the dump)."""
    out = json.loads(subprocess.run([*tool, "diversity"], check=True, capture_output=True, text=True).stdout)
    cms = docs["c_major_song"]["tracks"]
    t3 = [dict(t, notes=[dict(n, pitch=n["pitch"] + (0 if t["role"] in DRUM_ROLES else 3)) for n in t["notes"]]) for t in cms]
    x2 = [dict(t, notes=[dict(n, start=2 * n["start"], duration=2 * n["duration"]) for n in t["notes"]]) for t in cms]
    batch = [(name, docs[name]["tracks"]) for name in DIVERSITY_BATCH] + [("c_major_song_t3", t3), ("c_major_song_x2", x2)]
    fps = [py_fingerprint(tr) for _, tr in batch]
    refs = [(name, py_fingerprint(docs[name]["tracks"])) for name in DIVERSITY_REFS]
    refs = [(n, f) for n, f in refs if f]
    bad = checked = 0

    def check(label, ok):
        nonlocal bad, checked
        checked += 1
        if not ok:
            print(f"diversity: {label} mismatch")
            bad += 1
    n = len(batch)
    check("item count", len(out["items"]) == n)
    for i, item in enumerate(out["items"]):
        cpp_units = {tuple((u[2 * s], u[2 * s + 1]) for s in range(len(u) // 2)) for u in item["units"]}
        check(f"{batch[i][0]} units", cpp_units == fps[i])
    sim = [[py_jaccard(fps[i], fps[j]) if fps[i] and fps[j] else -1.0 for j in range(n)] for i in range(n)]
    for i in range(n):
        for j in range(n):
            check(f"similarity[{i}][{j}]", abs(out["similarity"][i][j] - sim[i][j]) < 1e-12)
    dups, with_fp, nearest = 0, 0, []
    for i in range(n):
        item = out["items"][i]
        if not fps[i]:
            check(f"{batch[i][0]} no fingerprint", not item["hasFingerprint"] and item["nearest"] == -1)
            continue
        with_fp += 1
        dup = next((j for j in range(i) if sim[i][j] >= 0.8), -1)
        dups += dup >= 0
        check(f"{batch[i][0]} duplicateOf", item["duplicateOf"] == dup)
        cands = [(1 - sim[i][j], j) for j in range(n) if j != i and sim[i][j] >= 0]
        if cands:
            d = min(c[0] for c in cands)
            nearest.append(d)
            check(f"{batch[i][0]} nearestDistance", abs(item["nearestDistance"] - d) < 1e-12)
        if refs:
            check(f"{batch[i][0]} nearestReferenceDistance", abs(item["nearestReferenceDistance"] - min(1 - py_jaccard(fps[i], f) for _, f in refs)) < 1e-12)
    check("duplicateRate", out["duplicateRateKnown"] == (with_fp >= 2) and (with_fp < 2 or abs(out["duplicateRate"] - dups / with_fp) < 1e-12))
    check("meanNearest", not nearest or abs(out["meanNearestDistance"] - sum(nearest) / len(nearest)) < 1e-12)
    covered = []
    for r, (name, f) in enumerate(refs):
        radius = min(1 - py_jaccard(f, g) for q, (_, g) in enumerate(refs) if q != r)
        if any(fp and ((1 - py_jaccard(fp, f)) < radius or py_jaccard(fp, f) == 1.0) for fp in fps):
            covered.append(name)
    check("coverageKnown", out["coverageKnown"] == (len(refs) >= 2 and with_fp >= 1))
    check("coverage", abs(out["coverage"] - len(covered) / len(refs)) < 1e-12)
    check("coveredReferences", out["coveredReferences"] == covered)
    check("disclaimer", "not a legal determination" in out["disclaimer"])
    return bad, checked


def adherence_expected(doc):
    """MG-271: items of the fixed metric_tool request (per section: bars = actual, energy 0.5, bass required, pad
    excluded; song: lead required, pitch class 1 excluded), recomputed from the dumped notes and sections."""
    tracks = doc["tracks"]
    secs = sorted(doc["sections"], key=lambda s: s["start_bar"])
    last_tick = max([n["start"] + n["duration"] for t in tracks for n in t["notes"]] + [s["end_tick"] for s in secs] + [1])
    bars = meter_bars(doc, 2 * last_tick + 100000)

    def bar_of(tick):
        return max(i for i, (s0, _, _) in enumerate(bars) if s0 <= tick)

    def live(n, a, b):
        return n["duration"] > 0 and a <= n["start"] < b
    dens = []
    for s in secs:
        cnt = sum(1 for t in tracks for n in t["notes"] if live(n, s["start_tick"], s["end_tick"]))
        dens.append(cnt / s["bars"] if s["bars"] > 0 else 0.0)
    mx = max(dens) if dens else 0.0
    items = []

    def note_region(notes, track, si):
        last = max(n["start"] for n in notes)
        return {"sectionIndex": si, "startBar": bar_of(min(n["start"] for n in notes)), "endBar": bar_of(last) + 1,
                "startTick": min(n["start"] for n in notes), "endTick": max(n["start"] + n["duration"] for n in notes),
                "track": track, "notes": len(notes)}
    for i, s in enumerate(secs):
        reg = {"sectionIndex": i, "startBar": s["start_bar"], "endBar": s["start_bar"] + s["bars"], "startTick": s["start_tick"],
               "endTick": s["end_tick"], "track": -1, "notes": 0}
        items.append(("section.bars", True, True, reg))
        if mx <= 0:
            items.append(("section.energy", False, False, reg))
        else:
            items.append(("section.energy", False, abs(dens[i] / mx - 0.5) <= 0.25 + 1e-12, reg))
        bass = any(live(n, s["start_tick"], s["end_tick"]) for t in tracks if t["role"] == "bass" for n in t["notes"])
        items.append(("section.required_role", True, bass, reg))
        found = False
        for ti, t in enumerate(tracks):
            if t["role"] != "pad":
                continue
            off = [n for n in t["notes"] if live(n, s["start_tick"], s["end_tick"])]
            if off:
                found = True
                items.append(("section.excluded_role", True, False, note_region(off, ti, i)))
        if not found:
            items.append(("section.excluded_role", True, True, reg))
    total_bars = max([s["start_bar"] + s["bars"] for s in secs] + [bar_of(max(0, max([n["start"] + n["duration"] for t in tracks for n in t["notes"]] + [0]) - 1)) + 1, 1])
    whole_end = max(max([n["start"] + n["duration"] for t in tracks for n in t["notes"]] + [s["end_tick"] for s in secs] + [0]),
                    bars[total_bars][0])
    whole = {"sectionIndex": -1, "startBar": 0, "endBar": total_bars, "startTick": 0, "endTick": whole_end, "track": -1, "notes": 0}
    lead = any(n["duration"] > 0 for t in tracks if t["role"] == "lead" for n in t["notes"])
    items.append(("song.required_role", True, lead, whole))
    found = False
    for ti, t in enumerate(tracks):
        if t["role"] in DRUM_ROLES:
            continue
        off = [n for n in t["notes"] if n["duration"] > 0 and n["pitch"] % 12 == 1]
        if off:
            found = True
            items.append(("song.excluded_pitch_class", True, False, note_region(off, ti, -1)))
    if not found:
        items.append(("song.excluded_pitch_class", True, True, whole))
    return items


def adherence_checks(tool, docs):
    bad = checked = 0
    for fx in ("c_major_song", "reference_trance", "drums_only"):
        if fx not in docs:
            continue
        out = json.loads(subprocess.run([*tool, "adherence", fx], check=True, capture_output=True, text=True).stdout)
        exp = adherence_expected(docs[fx])
        got = out["items"]
        checked += 1
        if len(got) != len(exp):
            print(f"adherence:{fx}: {len(got)} items, oracle {len(exp)}")
            bad += 1
            continue
        for k, (e, g) in enumerate(zip(exp, got)):
            reg = g["region"]
            actual = (g["constraint"], g["hard"], g["satisfied"],
                      {"sectionIndex": reg["sectionIndex"], "startBar": reg["startBar"], "endBar": reg["endBar"], "startTick": reg["startTick"],
                       "endTick": reg["endTick"], "track": reg["track"], "notes": len(reg["noteIds"])})
            checked += 1
            if actual != e:
                print(f"adherence:{fx} item {k}: C++ {actual} oracle {e}")
                bad += 1
        hard = sum(1 for e in exp if e[1] and not e[2])
        soft = sum(1 for e in exp if not e[1] and not e[2])
        checked += 1
        if (out["hardViolations"], out["softViolations"]) != (hard, soft):
            print(f"adherence:{fx}: violations {out['hardViolations']}/{out['softViolations']} oracle {hard}/{soft}")
            bad += 1
    return bad, checked


LOCALIZE_METRICS = ["pitch.range_semitones", "pitch.unique_count", "pitch.class_entropy_weighted"]


def localization_checks(tool, docs):
    """MG-272: bar and track slices recomputed here with the oracle's own pitch family on sliced copies of the dump."""
    bad = checked = 0
    for fx in ("c_major_song", "syncopated_expressive"):
        if fx not in docs:
            continue
        doc = docs[fx]
        tracks = doc["tracks"]
        last = max([n["start"] for t in tracks for n in t["notes"]] + [-1])
        bars = meter_bars(doc, last + 1) if last >= 0 else []
        bar_bounds = [(s0, s0 + tpb * nb) for s0, tpb, nb in bars]

        def sliced(keep):
            d = dict(doc)
            d["tracks"] = [dict(t, notes=[n for n in t["notes"] if keep(ti, n)]) for ti, t in enumerate(tracks)]
            return d
        expected = []
        for b, (a, e) in enumerate(bar_bounds):
            expected.append(("bar", b, pitch_family(sliced(lambda ti, n: a <= n["start"] < e))))
        for ti, t in enumerate(tracks):
            if t["notes"]:
                expected.append(("track", ti, pitch_family(sliced(lambda k, n: k == ti))))
        for mid in LOCALIZE_METRICS:
            out = json.loads(subprocess.run([*tool, "localize", fx, mid], check=True, capture_output=True, text=True).stdout)
            got = [s for s in out["slices"] if s["kind"] in ("bar", "track")]
            checked += 1
            if len(got) != len(expected):
                print(f"localize:{fx}:{mid}: {len(got)} bar/track slices, oracle {len(expected)}")
                bad += 1
                continue
            for (kind, idx, vals), s in zip(expected, got):
                ev = vals[mid]
                checked += 1
                if (kind, idx) != (s["kind"], s["index"]) or (ev is None) != s["unknown"] or (ev is not None and abs(ev - s["raw"]) > 1e-9):
                    print(f"localize:{fx}:{mid}: slice {kind} {idx} oracle={ev!r} C++={s}")
                    bad += 1
            known = sorted(s["value"] for s in got if s["kind"] == "bar" and not s["unknown"])
            if len(known) >= 2:
                med = known[len(known) // 2] if len(known) % 2 else (known[len(known) // 2 - 1] + known[len(known) // 2]) / 2
                for s in got:
                    if s["kind"] == "bar" and not s["unknown"]:
                        checked += 1
                        if abs(s["deviation"] - (s["value"] - med)) > 1e-12:
                            print(f"localize:{fx}:{mid}: bar {s['index']} deviation {s['deviation']} oracle {s['value'] - med}")
                            bad += 1
    return bad, checked


def compare(name, expected, actual):
    bad = 0
    for mid, ev in expected.items():
        if mid not in actual:
            print(f"{name}: {mid} missing from C++ output")
            bad += 1
            continue
        av = actual[mid]
        if ev is None:
            if not av["unknown"]:
                print(f"{name}: {mid} expected unknown, C++ raw={av['raw']}")
                bad += 1
        elif av["unknown"] or abs(av["raw"] - ev) > 1e-9:
            print(f"{name}: {mid} oracle={ev!r} C++={av}")
            bad += 1
    return bad


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main(argv):
    program = take_program(argv)
    if len(argv) < 2:
        print(__doc__)
        return 2
    tool = [argv[1], *program]
    fixtures = argv[2:] or ["empty", "single_note", "drums_only", "c_major_song", "dissonant_cluster", "syncopated_expressive", "reference_trance"]
    bad = checked = 0
    previews = []
    docs = {}
    for fx in fixtures:
        doc = json.loads(subprocess.run([*tool, "dump", fx], check=True, capture_output=True, text=True).stdout)
        actual = {m["id"]: m for m in doc["metrics"]}
        previews.append((fx, {k: v for k, v in actual.items() if k.startswith("audio.")}))
        docs[fx] = doc
        expected = {}
        expected.update(pitch_family(doc))
        expected.update(interval_family(doc))
        expected.update(harmonic_family(doc))
        expected.update(voice_family(doc))
        expected.update(tension_family(doc))
        expected.update(rhythm_family(doc))
        expected.update(groove_family(doc))
        expected.update(texture_family(doc))
        expected.update(form_family(doc))
        expected.update(development_family(doc))
        expected.update(expressive_family(doc))
        bad += compare(fx, expected, actual)
        checked += len(expected)
    abad, achecked = audio_checks(tool, previews)  # MG-269
    bad += abad
    checked += achecked
    if all(name in docs for name in DIVERSITY_BATCH):  # MG-270 (needs every reference fixture)
        dbad, dchecked = diversity_checks(tool, docs)
        bad += dbad
        checked += dchecked
    abad2, achecked2 = adherence_checks(tool, docs)  # MG-271
    bad += abad2
    checked += achecked2
    lbad, lchecked = localization_checks(tool, docs)  # MG-272
    bad += lbad
    checked += lchecked
    print(f"metric_family_oracle: {checked} values checked over {len(fixtures)} fixtures, {bad} mismatches")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
