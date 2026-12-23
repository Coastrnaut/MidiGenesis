"""RP-783, OPP-02: a melody written relative to the chords. Tune, chords and planted notes written by hand.
usage: python -X utf8 -I melody.py"""
SCALE = {0, 2, 4, 5, 7, 9, 11}  # C major
CHORDS = {"C": (0, "M"), "Am": (9, "m"), "F": (5, "M"), "G": (7, "7"), "Dm": (2, "m"), "Em": (4, "m"), "E": (4, "7"), "Fm": (5, "m")}
TONES = {"M": (0, 4, 7), "m": (0, 3, 7), "7": (0, 4, 7)}
COLOUR = {"M": (2, 11), "m": (2, 10), "7": (2, 10)}  # ninth and seventh; my choice, Keller2007a leaves it to the user
ROW = ["C", "Am", "F", "G", "C", "Am", "Dm", "G"]
OTHER = {"minor start": ["Am", "F", "C", "G", "Am", "F", "C", "G"], "falling": ["F", "G", "Em", "Am", "F", "G", "C", "C"],
         "borrowed": ["C", "E", "Am", "F", "C", "E", "F", "Fm"], "two-five": ["Dm", "G", "C", "C", "Dm", "G", "Am", "Am"]}
# (bar, eighth in the bar, pitch, eighths)
TUNE = [(0, 0, 64, 2), (0, 2, 65, 1), (0, 3, 67, 1), (0, 4, 72, 3), (0, 7, 71, 1),      # 0-4
        (1, 0, 69, 3), (1, 3, 71, 1), (1, 4, 72, 2), (1, 6, 69, 2),                     # 5-8
        (2, 0, 69, 2), (2, 2, 67, 1), (2, 3, 65, 1), (2, 4, 72, 4),                     # 9-12
        (3, 0, 71, 2), (3, 2, 69, 1), (3, 3, 67, 1), (3, 4, 74, 4),                     # 13-16
        (4, 0, 64, 2), (4, 2, 65, 1), (4, 3, 67, 1), (4, 4, 76, 3), (4, 7, 74, 1),      # 17-21
        (5, 0, 72, 3), (5, 3, 71, 1), (5, 4, 69, 2), (5, 6, 64, 2),                     # 22-25
        (6, 0, 65, 2), (6, 2, 67, 1), (6, 3, 69, 1), (6, 4, 74, 3), (6, 7, 72, 1),      # 26-30
        (7, 0, 71, 2), (7, 2, 69, 1), (7, 3, 71, 1), (7, 4, 67, 4)]                     # 31-34
WRONG = [("minor third on the first beat of a major chord", {0: 63}), ("C sharp on beat 3 of A minor", {7: 73}),
         ("a held C over G, never resolved", {16: 72}), ("a held F over C, then a tritone away", {3: 65}),
         ("C sharp on a weak note, reached and left by leaps", {1: 61}), ("B flat on a weak note, left by a third", {18: 70}),
         ("E flat on a weak note, left by a tritone", {27: 63}), ("F sharp held as the last note over G", {34: 66}),
         ("C sharp on a weak note, left by a third", {23: 73}), ("C sharp held over F", {12: 73})]
RIGHT = [("chromatic approach F sharp to G", {1: 66}), ("suspension C to B over G", {13: 72, 14: 71}),
         ("the A of the next chord comes early", {4: 69}), ("leaning note D to C over A minor", {22: 74, 23: 72}),
         ("blue third over C, falling", {20: 75}), ("E of A minor held into D minor", {26: 64}),
         ("chromatic neighbour B, B flat, B", {32: 70}), ("ninth as the last note", {34: 69})]
FREE = 10**9


def pcs(chord, table):
    root, kind = CHORDS[chord]
    return {(root + x) % 12 for x in table[kind]}


def strong(n):
    return n[1] in (0, 4)


def category(notes, i, row):
    """C, L, A, S, or None = a finding."""
    p, tones, colour = notes[i][2], pcs(row[notes[i][0]], TONES), pcs(row[notes[i][0]], COLOUR)
    if p % 12 in tones:
        return "C"
    if p % 12 in colour:
        return "L"
    if strong(notes[i]) or i + 1 == len(notes):
        return None
    q = notes[i + 1]
    if abs(q[2] - p) == 1 and q[2] % 12 in pcs(row[q[0]], TONES) | pcs(row[q[0]], COLOUR):
        return "A"
    return "S" if p % 12 in SCALE and 0 < abs(q[2] - p) <= 2 else None


def measures(notes, row):
    s = [n for n in notes if strong(n)]
    fit = lambda x: sum(n[2] % 12 in pcs(row[n[0]], TONES) for n in x) / len(x)
    return {"strong-beat fit": fit(s), "fit of all notes": fit(notes), "in the scale": sum(n[2] % 12 in SCALE for n in notes) / len(notes),
            "category check": -sum(category(notes, i, row) is None for i in range(len(notes)))}


def planted(change):
    return [n if i not in change else (n[0], n[1], change[i], n[3]) for i, n in enumerate(TUNE)]


def snap(row):  # own copy of followHarmony, SNAP
    out, prev = [], None
    for n in TUNE:
        p, tones = n[2], pcs(row[n[0]], TONES)
        if strong(n) and p % 12 not in tones:
            d = next(d for d in range(1, 12) if (p - d) % 12 in tones or (p + d) % 12 in tones)
            lo, hi = (p - d) % 12 in tones, (p + d) % 12 in tones
            p = p + d if hi and (not lo or (prev is not None and abs(p + d - prev) < abs(p - d - prev))) else p - d
        out.append((n[0], n[1], p, n[3]))
        prev = p
    return out


def snap_shape(row):
    """Tried afterwards: SNAP, but of the chord tones within a fifth it takes the one that keeps the steps' directions (3 for a turned step)."""
    sign, out = lambda x: (x > 0) - (x < 0), []
    for i, n in enumerate(TUNE):
        p, tones = n[2], pcs(row[n[0]], TONES)
        if strong(n) and p % 12 not in tones:
            def cost(q):
                turned = i > 0 and sign(q - out[-1][2]) != sign(p - TUNE[i - 1][2])
                turned += i + 1 < len(TUNE) and sign(TUNE[i + 1][2] - q) != sign(TUNE[i + 1][2] - p)
                return abs(q - p) + 3 * turned, q
            p = min((q for q in range(p - 7, p + 8) if q % 12 in tones), key=cost)
        out.append((n[0], n[1], p, n[3]))
    return out


def step(p, k):
    s = sorted(SCALE)
    base = max(x for x in s if x <= p % 12)
    i = s.index(base) + 7 * (p // 12) + k
    return s[i % 7] + 12 * (i // 7) + p % 12 - base


def transpose(row):  # own copy of followHarmony, TRANSPOSE
    out = []
    for n in TUNE:
        root, s = CHORDS[row[n[0]]][0], sorted(SCALE)
        d = s.index(root)
        out.append((n[0], n[1], step(n[2], d if d < 7 - d else d - 7), n[3]))
    return out


def realise(cats, row, count=False):
    """Nearest tune that obeys the category line (cost: semitones moved, 3 for a turned step), or how many obey it with every step direction kept."""
    n = len(TUNE)
    sign = lambda x: (x > 0) - (x < 0)

    def allowed(i, p):
        c, tones, colour = cats[i], pcs(row[TUNE[i][0]], TONES), pcs(row[TUNE[i][0]], COLOUR)
        return p % 12 in {"C": tones, "L": colour, "S": SCALE | tones, "A": set(range(12))}[c]

    def joined(i, p, q):  # note i at p, next note at q
        if abs(q - p) > 12 or (cats[i] == "S" and not 0 < abs(q - p) <= 2):
            return False
        return cats[i] != "A" or (abs(q - p) == 1 and q % 12 in pcs(row[TUNE[i + 1][0]], TONES) | pcs(row[TUNE[i + 1][0]], COLOUR))

    pitches = range(55, 85)
    if count:
        ways = {p: 1 for p in pitches if allowed(n - 1, p)}
        for i in range(n - 2, -1, -1):
            want = sign(TUNE[i + 1][2] - TUNE[i][2])
            ways = {p: sum(w for q, w in ways.items() if joined(i, p, q) and sign(q - p) == want) for p in pitches if allowed(i, p)}
        return sum(ways.values())
    best = {p: (abs(p - TUNE[-1][2]), [p]) for p in pitches if allowed(n - 1, p)}
    for i in range(n - 2, -1, -1):
        want, new = sign(TUNE[i + 1][2] - TUNE[i][2]), {}
        for p in pitches:
            if allowed(i, p):
                o = [(c + abs(p - TUNE[i][2]) + 3 * (sign(q - p) != want), [p] + r) for q, (c, r) in best.items() if joined(i, p, q)]
                if o:
                    new[p] = min(o)
        best = new
    if not best:
        return None
    return [(a[0], a[1], p, a[3]) for a, p in zip(TUNE, min(best.values())[1])]


def compare(notes, row):
    m = measures(notes, row)
    sign = lambda x: (x > 0) - (x < 0)
    same = sum(sign(notes[i + 1][2] - notes[i][2]) == sign(TUNE[i + 1][2] - TUNE[i][2]) for i in range(len(TUNE) - 1)) / (len(TUNE) - 1)
    return m["strong-beat fit"], m["fit of all notes"], -m["category check"], same, sum(abs(a[2] - b[2]) for a, b in zip(notes, TUNE)) / len(TUNE)


if __name__ == "__main__":
    base = measures(TUNE, ROW)
    cats = [category(TUNE, i, ROW) for i in range(len(TUNE))]
    print("the written tune:", {k: round(v, 2) for k, v in base.items()}, "".join(c or "?" for c in cats))
    print("\nPart A: found = the measure is worse than for the written tune")
    for title, cases in (("wrong", WRONG), ("right but unusual", RIGHT)):
        found = dict.fromkeys(base, 0)
        for why, change in cases:
            m = measures(planted(change), ROW)
            hit = [k for k in m if m[k] < base[k] - 1e-9]
            for k in hit:
                found[k] += 1
            print(f"  {title}: {why}: {', '.join(hit) or 'nothing'}")
        print(f"  == {title}, {len(cases)} cases: {found}")
    print("\nPart B: strong-beat fit, fit of all notes, findings, steps with the same direction, semitones moved per note")
    for name, row in OTHER.items():
        print(f"  {name}: {' '.join(row)}")
        for way, notes in (("as written", TUNE), ("SNAP", snap(row)), ("SNAP shape*", snap_shape(row)), ("TRANSPOSE", transpose(row)), ("categories", realise(cats, row))):
            if notes is None:
                print(f"    {way:11} no tune obeys the line")
            else:
                a, b, c, d, e = compare(notes, row)
                print(f"    {way:11} {a:.2f} {b:.2f} {c:2d} {d:.2f} {e:.2f}")
        print(f"    different tunes that obey the same line and directions: {realise(cats, row, count=True):.2e}")
    print("  * tried after the first result was known")
    print(f"  own chords: tunes that obey the line and directions: {realise(cats, ROW, count=True):.2e}")
