"""RP-783, OPP-06: does the shortest description find planted phrase borders? Songs written by hand; own copies of the rules.
usage: python -X utf8 -I phrases.py"""
import math
import time

H, G, MATCH = 1.0, 1.3, 0.75  # weights of Dai2020automatic; the product's own limit for "recurs"

# One bar = list of (sixteenth, pitch, length in sixteenths). Chord root per bar gives the bass note.
A = [[(0, 64, 4), (4, 67, 4), (8, 72, 6), (14, 71, 2)], [(0, 69, 8), (8, 67, 4), (12, 64, 4)],
     [(0, 65, 4), (4, 69, 4), (8, 74, 4), (12, 72, 4)], [(0, 71, 12)], [(0, 67, 6), (6, 69, 2), (8, 71, 4)]]
B = [[(2, 76, 2), (4, 76, 2), (6, 74, 2), (8, 72, 8)], [(2, 74, 2), (4, 74, 2), (6, 72, 2), (8, 69, 8)],
     [(0, 65, 2), (2, 67, 2), (4, 69, 2), (6, 71, 2), (8, 72, 2), (10, 74, 2), (12, 76, 4)], [(0, 74, 10)]]
C = [[(0, 60, 16)], [(0, 63, 8), (8, 62, 8)], [(4, 58, 4), (8, 60, 8)], [(0, 55, 3), (3, 58, 3), (6, 62, 6)]]
D = [[(0, 79, 1), (1, 77, 1), (2, 79, 2), (6, 74, 2), (10, 77, 2)], [(3, 72, 3), (6, 75, 3), (9, 79, 3)],
     [(0, 70, 5), (5, 72, 5), (10, 67, 2)], [(0, 68, 2), (4, 68, 2), (7, 67, 5)]]
ROOTS = {"A": [48, 45, 41, 43, 43], "B": [45, 41, 38, 43], "C": [48, 44, 46, 43], "D": [51, 48, 46, 44]}
TUNE = {"A": A, "B": B, "C": C, "D": D}
DRUMS = [(0, 36, 1), (4, 38, 1), (8, 36, 1), (12, 38, 1)]
ENDING = [(0, 62, 2), (2, 66, 2), (5, 69, 3), (8, 74, 2), (11, 78, 1)]


def phrase(name, bars=4, up=0, ending=False, drums=True, bass=True):
    out = []
    for i in range(bars):
        lead = ENDING if ending and i == bars - 1 else TUNE[name][i]
        out.append({"lead": [(t, p + up, d) for t, p, d in lead],
                    "bass": [(0, ROOTS[name][i] + up, 8), (8, ROOTS[name][i] + up, 8)] if bass else [],
                    "drums": DRUMS if drums else []})
    return out


def song(parts):
    """parts: list of (letter, bars). Returns bars and the true list of (start, letter)."""
    bars, truth = [], []
    for letter, p in parts:
        truth.append((len(bars), letter))
        bars += [dict(b) for b in p]
    return bars, truth


def songs():
    a, b, c, d = (phrase(x) for x in "ABCD")
    s = {"P1 AABA": song([("A", a), ("A", a), ("B", b), ("A", a)]),
         "P2 ABABCB": song([("A", a), ("B", b), ("A", a), ("B", b), ("C", c), ("B", b)]),
         "P3 ABAB": song([("A", a), ("B", b), ("A", a), ("B", b)]),
         "P4 ABCD": song([("A", a), ("B", b), ("C", c), ("D", d)]),
         "P5 AA'BA'": song([("A", a), ("A", phrase("A", ending=True)), ("B", b), ("A", phrase("A", ending=True))]),
         "P6 A+2": song([("A", a), ("A", phrase("A", up=2)), ("B", b), ("A", a)]),
         "P7 one bar x16": song([("A", [a[0]] * 16)])}
    a5, b3 = phrase("A", 5), phrase("B", 3)
    form = [("A", a5), ("A", a5), ("B", b3), ("A", a5)]
    s["P8 5+5+3+5"] = song(form)
    bars, truth = song(form)
    for i, x in enumerate(bars):
        x["drums"] = DRUMS if i >= 7 else []
    s["P9 decoy drums"] = (bars, truth)
    s["P10 parts change"] = song([("A", phrase("A", 5, drums=False)), ("A", a5), ("B", phrase("B", 3, bass=False)), ("A", a5)])
    return s


# ---------- likeness of two bars: own copy of the product's rule (metric_form.cpp, build) ----------
def material(bar):
    n = bar["lead"] + bar["bass"]
    low = min((p for _, p, _ in n), default=0)
    return {(t, p - low) for t, p, _ in n}


def likeness(bars):
    m = [material(b) for b in bars]
    return [[len(x & y) / len(x | y) if x and y else 0.0 for y in m] for x in m]


# ---------- (a) the shortest description, exact search ----------
def shortest(bars, longest=16):
    n, s = len(bars), likeness(bars)
    alike = lambda i, j, k: sum(s[i + r][j + r] for r in range(k)) / k >= MATCH
    seen = [[(i, k) for k in range(2, min(longest, n - i) + 1)] for i in range(n)]
    best = [math.inf, None]
    steps = [0]

    def go(i, used, cost, out, fresh):
        steps[0] += 1
        if cost >= best[0] - 1e-9 or steps[0] > 3_000_000:
            return
        if i == n:
            best[:] = [cost, out]
            return
        for g, (j, k) in enumerate(used):  # a repeat of a phrase already used costs only H
            if i + k <= n and alike(j, i, k):
                go(i + k, used, cost + H, out + [(i, g)], False)
        for _, k in reversed(seen[i]):
            if not fresh or any(alike(i, j, k) for j in range(i + k, n - k + 1)):  # two unrepeated neighbours are never shorter
                again = any(alike(i, j, k) for j in range(i + k, n - k + 1))
                go(i + k, used + [(i, k)], cost + H + G * k, out + [(i, len(used))], not again)
        if n - i == 1:  # a single last bar
            go(n, used + [(i, 1)], cost + H + G, out + [(i, len(used))], True)
    go(0, [], 0.0, [], False)
    return [(i, chr(65 + g)) for i, g in best[1]], best[0], steps[0]


# ---------- (b) today's border finder: own copy of formSegment (structure_adherence.cpp:311) ----------
def today(bars):
    rows = []
    for b in bars:
        r = [math.log1p(len(b[k])) for k in ("lead", "bass", "drums")]
        z = math.sqrt(sum(x * x for x in r))
        rows.append([x / z for x in r] if z else r)
    cos = lambda a, b: sum(x * y for x, y in zip(a, b)) / (math.hypot(*a) * math.hypot(*b)) if any(a) and any(b) else 0.0
    n = len(rows)
    nov = [0.0] * (n + 1)
    for t in range(1, n):
        v = [(1 if (i < 0) == (j < 0) else -1) * cos(rows[t + i], rows[t + j]) for i in range(-2, 2) for j in range(-2, 2)
             if 0 <= t + i < n and 0 <= t + j < n]
        nov[t] = sum(v) / len(v)
    cut = sum(nov[1:n]) / (n - 1)
    peaks = sorted((t for t in range(1, n) if nov[t] >= cut and nov[t] >= nov[t - 1] and nov[t] >= nov[t + 1]), key=lambda t: (-nov[t], t))
    borders = []
    for t in peaks:
        if 2 <= t <= n - 2 and all(abs(t - b) >= 2 for b in borders):
            borders.append(t)
    starts = [0] + sorted(borders)
    means = [[sum(c) / len(c) for c in zip(*rows[a:z])] for a, z in zip(starts, starts[1:] + [n])]
    labels = []
    for i, m in enumerate(means):
        j = max(range(i), key=lambda j: cos(m, means[j]), default=None)
        labels.append(labels[j] if j is not None and cos(m, means[j]) >= 0.95 else max(labels, default=-1) + 1)
    return [(s, chr(65 + x)) for s, x in zip(starts, labels)]


# ---------- (c) today's phrase rule: a rest of a beat or more; a phrase that starts in a bar gives a border there ----------
def rests(bars):
    notes = [(16 * i + t, d) for i, b in enumerate(bars) for t, _, d in sorted(b["lead"])]
    out, end = [(0, "?")], notes[0][0]
    for t, d in notes:
        if t - end >= 4 and t // 16 > out[-1][0]:
            out.append((t // 16, "?"))
        end = max(end, t + d)
    return out


def grid(bars):
    return [(i, "?") for i in range(0, len(bars), 4)]


# ---------- measures ----------
def f_borders(truth, found, near):
    a, b = [s for s, _ in truth if s], [s for s, _ in found if s]
    if not a and not b:
        return 1.0
    hit, free = 0, list(b)
    for x in a:  # borders lie at least two bars apart, so nearest-first is enough here
        y = min(free, key=lambda y: abs(x - y), default=None)
        if y is not None and abs(x - y) <= near:
            hit += 1
            free.remove(y)
    return 2 * hit / (len(a) + len(b)) if hit else 0.0


def f_pairs(truth, found, n):
    def label(x):
        out = []
        for i in range(n):
            out.append([l for s, l in x if s <= i][-1])
        return out
    a, b = label(truth), label(found)
    P = [(a[i] == a[j], b[i] == b[j]) for i in range(n) for j in range(i)]
    both, x, y = sum(p and q for p, q in P), sum(p for p, _ in P), sum(q for _, q in P)
    return 2 * both / (x + y) if x + y else 1.0


def text(x):
    return " ".join(f"{l}{s + 1}" for s, l in x)


if __name__ == "__main__":
    S = songs()
    bars, truth = S["P8 5+5+3+5"]
    moved = [(s + 1 if s else 0, l) for s, l in truth]
    named = [(s, "A") for s, l in truth]
    print("check of the measure: true", f_borders(truth, truth, 0), "moved one bar", f_borders(truth, moved, 0), f_borders(truth, moved, 1),
          "| B called A: borders", f_borders(truth, named, 0), "pairs", round(f_pairs(truth, named, len(bars)), 2), "true pairs", f_pairs(truth, truth, len(bars)))
    total = {}
    for name, (bars, truth) in S.items():
        t0 = time.time()
        short, cost, steps = shortest(bars)
        dt = time.time() - t0
        print(f"\n{name}: true {text(truth)} | cost {cost:.1f}, {steps} steps, {dt:.2f} s")
        for way, found in (("shortest", short), ("today", today(bars)), ("rests", rests(bars)), ("grid4", grid(bars))):
            e, w = f_borders(truth, found, 0), f_borders(truth, found, 1)
            pair = f_pairs(truth, found, len(bars)) if way in ("shortest", "today") else None
            print(f"  {way:9} exact {e:.2f} near {w:.2f} pairs {'-' if pair is None else format(pair, '.2f')}  {text(found)}")
            if not name.startswith("P7"):
                total.setdefault(way, []).append((e, w))
    print()
    for way, v in total.items():
        print(f"mean over 9 songs, {way}: exact {sum(e for e, _ in v) / len(v):.2f}, within one bar {sum(w for _, w in v) / len(v):.2f}")

    # Tried after the result above was known; it cannot rescue the rule fixed before the run.
    print("\nafterwards: exact border F of the shortest description with other limits for a match")
    for limit in (1.0, 0.9, 0.75, 0.6):
        MATCH = limit
        got = {name.split()[0]: f_borders(t, shortest(b)[0], 0) for name, (b, t) in S.items()}
        rest = [v for k, v in got.items() if k != "P7"]
        print(f"  limit {limit}: mean over 9 songs {sum(rest) / 9:.2f} | " + " ".join(f"{k} {v:.2f}" for k, v in got.items()))
    MATCH = 0.75
    print("afterwards: time of the exact search on longer songs")
    a, b, c, d = (phrase(x) for x in "ABCD")
    for parts in (2, 3):
        long, _ = song([("A", a), ("B", b), ("A", a), ("B", b), ("C", c), ("B", b)] * parts)
        t0 = time.time()
        _, cost, steps = shortest(long)
        print(f"  {len(long)} bars: {steps} steps{' (stopped at the limit, not exact)' if steps > 3_000_000 else ''}, {time.time() - t0:.1f} s, cost {cost:.1f}")
    s = likeness(S["P2 ABABCB"][0])
    print("likeness of bars 3-8 and 19-24 in P2:", " ".join(f"{s[2 + i][18 + i]:.2f}" for i in range(6)))
